#include "board.h"
#include "controller.h"
#include "display/display.h"
#include "display/ssd1306.h"
#include "display/ssd1331.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "maple.h"
#include "maple/maple_transport.h"
#include "menu.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "rumble.h"
#include "settings.h"
#include "vmu/vmu.h"
#include "vmu/vmu_lcd.h"
#include "vmu/vmu_timer.h"
#include <string.h>

// set true for one boot to reset settings and palettes (VMU saves are kept)
#define FORCE_SETTINGS_RESET false

static struct repeating_timer rumbleTimer;
static bool rumbleTimerRunning;

static void runOnDemandMenu(void);
static void runMenuIfComboHeld(void);
static void requestPageChangeIfComboHeld(void);

static void runOnDemandMenu(void)
{
  // park Maple before changing settings or touching shared peripheral state
  mapleRequestPause();

  while (!mapleIsPaused()) {
    tight_loop_contents();
  }

  gpio_set_irq_enabled(BOARD_PAGE_BUTTON, GPIO_IRQ_EDGE_FALL, false);
  gpio_set_irq_enabled(BOARD_INPUT_ACT, GPIO_IRQ_EDGE_FALL, false);
  gpio_set_dir(BOARD_INPUT_ACT, GPIO_IN);

  if (rumbleTimerRunning) {
    cancel_repeating_timer(&rumbleTimer);
    rumbleTimerRunning = false;
  }

  pwm_set_gpio_level(BOARD_RUMBLE, 0);
  rumbleClearCommandsForMenu();
  vmuTimerStopBuzzer();
  vmuTimerRefreshRtc();

  // with core 1 parked, all VMU writes are final. Drain them before the menu
  // can alter settings or the selected page
  vmuAllowImmediateFlush();
  do {
    while (vmuHasDirtySectors()) {
      vmuFlushOneDirtySector();
    }

    vmuApplyPendingPageChange();
    vmuActivatePageAfterFlush();
  } while (vmuHasDirtySectors());
  settingsFlushPendingToFlash();

  // finish pending writes before letting the menu change the selected VMU
  vmuLcdStartCalibrationWarning(false);
  menuRun();
  settingsWriteFlash();
  displayClear();
  displayFlush();

  if (settingsEitherSlotIs(PERIPHERAL_VMU)) {
    vmuLoadAndCheckPage();

    while (vmuHasDirtySectors()) {
      vmuFlushOneDirtySector();
    }

    vmuLcdRequestRedraw();
    vmuLcdRenderPending();
  }

  // rebuild replies and restart the peripherals with the new settings
  vmuTimerStopBuzzer();
  vmuTimerRefreshRtc();
  settingsRestrictBoardOptions();
  controllerConfigureAxes();
  controllerClampSavedThresholds();
  controllerSetupInputs();
  controllerResetInputHistory();
  mapleInitReplies();
  vmuLcdStartPageNumber();
  vmuLcdStartCalibrationWarning(controllerNeedsCalibration());

  if (settingsEitherSlotIs(PERIPHERAL_RUMBLE)) {
    rumbleTimerRunning = add_repeating_timer_us(-RUMBLE_TIMER_INTERVAL_US, rumbleUpdateMotorTimer, NULL, &rumbleTimer);
  }

  gpio_acknowledge_irq(BOARD_PAGE_BUTTON, GPIO_IRQ_EDGE_FALL);
  gpio_acknowledge_irq(BOARD_INPUT_ACT, GPIO_IRQ_EDGE_FALL);
  controllerResetActivityTimer();
  gpio_set_irq_enabled(BOARD_PAGE_BUTTON, GPIO_IRQ_EDGE_FALL, flashData.sys.pageButtonEnable);
  gpio_set_irq_enabled(BOARD_INPUT_ACT, GPIO_IRQ_EDGE_FALL, flashData.sys.autoResetEnable);
  mapleResume();
}

static void runMenuIfComboHeld(void)
{
  static bool holdStarted;
  static bool waitForRelease;
  static uint32_t holdStart;

  bool pressed = false;

  if (flashData.sys.inGameMenuEnable) {
    switch (flashData.sys.menuCombo) {
    case MENU_COMBO_X_Y_START:
      pressed = !gpio_get(BOARD_BUTTON_X) && !gpio_get(BOARD_BUTTON_Y) && !gpio_get(BOARD_BUTTON_START);
      break;

    case MENU_COMBO_A_B_X_Y:
      pressed = !gpio_get(BOARD_BUTTON_A) && !gpio_get(BOARD_BUTTON_B) && !gpio_get(BOARD_BUTTON_X) && !gpio_get(BOARD_BUTTON_Y);
      break;

    case MENU_COMBO_DOWN_A_X:
      pressed = !gpio_get(BOARD_BUTTON_DOWN) && !gpio_get(BOARD_BUTTON_A) && !gpio_get(BOARD_BUTTON_X);
      break;
    }
  }

  if (!pressed) {
    holdStarted = false;
    waitForRelease = false;
  } else if (!waitForRelease) {
    const uint32_t now = to_ms_since_boot(get_absolute_time());

    if (!holdStarted) {
      holdStart = now;
      holdStarted = true;
    } else if ((uint32_t)(now - holdStart) >= flashData.sys.menuComboTimer250ms * 250u) {
      waitForRelease = true;
      runOnDemandMenu();
    }
  }
}

static void requestPageChangeIfComboHeld(void)
{
  // the dedicated page button has its own toggle and interrupt
  if (!flashData.sys.pageComboEnable) {
    return;
  }

  // check GPIOs on core 0 so page cycling also works without Maple polls
  bool pressed = false;
  uint previousButton = BOARD_BUTTON_LEFT;
  uint nextButton = BOARD_BUTTON_RIGHT;

  switch (flashData.sys.pageButtonCombo) {
  case PAGE_COMBO_START_LR:
    pressed = !gpio_get(BOARD_BUTTON_START);
    break;

  case PAGE_COMBO_START_UD:
    pressed = !gpio_get(BOARD_BUTTON_START);
    previousButton = BOARD_BUTTON_UP;
    nextButton = BOARD_BUTTON_DOWN;
    break;

  case PAGE_COMBO_A_X_LR:
    pressed = !gpio_get(BOARD_BUTTON_A) && !gpio_get(BOARD_BUTTON_X);
    break;

  case PAGE_COMBO_ABXY_LR:
    pressed = !gpio_get(BOARD_BUTTON_A) && !gpio_get(BOARD_BUTTON_B) && !gpio_get(BOARD_BUTTON_X) && !gpio_get(BOARD_BUTTON_Y);
    break;
  }

  if (pressed) {
    if (!gpio_get(nextButton)) {
      vmuRequestPageChange(1);
    } else if (!gpio_get(previousButton)) {
      vmuRequestPageChange(-1);
    }
  }
}

int main(void)
{
  adc_init();
  adc_set_clkdiv(0);

  // latch the power-on combo before VMU migration or the splash screen
  for (int i = 0; i < NUM_COMMON_BUTTONS; i++) {
    gpio_init(buttonInfos[i].pin);
    gpio_set_dir(buttonInfos[i].pin, GPIO_IN);
    gpio_pull_up(buttonInfos[i].pin);
  }

  const bool startupMenu = !gpio_get(BOARD_BUTTON_Y) && !gpio_get(BOARD_BUTTON_START);

  settingsLoad();

  // input activity pin (faux open drain)
  gpio_init(BOARD_INPUT_ACT);
  gpio_disable_pulls(BOARD_INPUT_ACT);
  gpio_pull_up(BOARD_INPUT_ACT);
  gpio_set_dir(BOARD_INPUT_ACT, GPIO_OUT);
  gpio_put(BOARD_INPUT_ACT, 0);
  gpio_set_dir(BOARD_INPUT_ACT, GPIO_IN);

  // finish any interrupted page conversion and migrate all 1.5 VMUs before
  // display initialization, the splash screen, or Maple polling starts
  const bool resetSettings = vmuMigrateBeforeSplash();

  // set up the OLED I2C bus before probing the display
  i2c_init(SSD1306_I2C, I2C_CLOCK * 1000);
  gpio_set_function(BOARD_OLED_I2C_SDA, GPIO_FUNC_I2C);
  gpio_set_function(BOARD_OLED_I2C_SCL, GPIO_FUNC_I2C);
  gpio_pull_up(BOARD_OLED_I2C_SDA);
  gpio_pull_up(BOARD_OLED_I2C_SCL);
  sleep_ms(20);

  const uint8_t detectedOledType = !ssd1306Detect();

  settingsApplyDefaultsIfNeeded(resetSettings || FORCE_SETTINGS_RESET, detectedOledType);
  settingsRestrictBoardOptions();
  controllerConfigureAxes();
  controllerClampSavedThresholds();
  controllerSetupInputs();

#ifdef BOARD_BUZZER
  gpio_init(BOARD_BUZZER);
  gpio_set_function(BOARD_BUZZER, GPIO_FUNC_PWM);
  gpio_set_drive_strength(BOARD_BUZZER, GPIO_DRIVE_STRENGTH_2MA); // emi mitigation
  gpio_set_slew_rate(BOARD_BUZZER, GPIO_SLEW_RATE_SLOW);
  const uint slice = pwm_gpio_to_slice_num(BOARD_BUZZER);
  pwm_set_enabled(slice, false);
  pwm_set_clkdiv(slice, (float)clock_get_hz(clk_sys) / BUZZER_CLOCK_HZ);
  pwm_set_chan_level(slice, pwm_gpio_to_channel(BOARD_BUZZER), 0u);
#endif

  // allow the cold RTC oscillator and initial EEPROM refresh to finish
  sleep_ms(200);
  vmuTimerInit();

  if (flashData.sys.oledType != detectedOledType) {
    flashData.sys.oledType = detectedOledType;
    settingsWriteFlash();
  }

  if (flashData.sys.oledType) { // set up SPI for SSD1331 OLED
    spi_init(SSD1331_SPI, SSD1331_SPEED);
    spi_set_format(SSD1331_SPI, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST);
    gpio_set_function(BOARD_OLED_SPI_SCK, GPIO_FUNC_SPI);
    gpio_set_function(BOARD_OLED_SPI_MOSI, GPIO_FUNC_SPI);

    gpio_init(BOARD_OLED_DC);
    gpio_set_dir(BOARD_OLED_DC, GPIO_OUT);
    gpio_put(BOARD_OLED_DC, 1);
    gpio_init(BOARD_OLED_RESET);
    gpio_set_dir(BOARD_OLED_RESET, GPIO_OUT);

    ssd1331InitDma();
    ssd1331ResetPanel();
    ssd1331ShowSplash();
  } else {
    ssd1306Init();
    ssd1306ShowSplash();
  }

  // startup access ignores the in-game enable flag; Maple and rumble haven't started
  if (startupMenu) {
    menuRun();
    settingsWriteFlash();
    displayClear();
    displayFlush();
  }

  // PWM setup for rumble
  gpio_init(BOARD_RUMBLE);
  gpio_set_function(BOARD_RUMBLE, GPIO_FUNC_PWM);
  gpio_disable_pulls(BOARD_RUMBLE);
  gpio_set_drive_strength(BOARD_RUMBLE, GPIO_DRIVE_STRENGTH_2MA); // emi mitigation
  gpio_set_slew_rate(BOARD_RUMBLE, GPIO_SLEW_RATE_SLOW);
  uint rumbleSlice = pwm_gpio_to_slice_num(BOARD_RUMBLE);

  pwm_config config = pwm_get_default_config();
  pwm_config_set_clkdiv(&config, 16.f);
  pwm_init(rumbleSlice, &config, true);
  pwm_set_gpio_level(BOARD_RUMBLE, 0);

  rumbleInitSharedState();
  vmuInitSharedState();

  // page cycle interrupt
  gpio_init(BOARD_PAGE_BUTTON);
  gpio_set_dir(BOARD_PAGE_BUTTON, GPIO_IN);
  gpio_pull_up(BOARD_PAGE_BUTTON);
  gpio_set_irq_enabled(BOARD_PAGE_BUTTON, GPIO_IRQ_EDGE_FALL, flashData.sys.pageButtonEnable);
  gpio_add_raw_irq_handler(BOARD_PAGE_BUTTON, vmuPageButtonIrq);
  irq_set_enabled(IO_IRQ_BANK0, true); // enable all gpio interrupts (pagetoggle and input_act)

  // read current VMU into memory
  if (settingsEitherSlotIs(PERIPHERAL_VMU)) {
    vmuLoadAndCheckPage();
  }

  gpio_add_raw_irq_handler(BOARD_INPUT_ACT, controllerSoftResetIrq);
  gpio_set_irq_enabled(BOARD_INPUT_ACT, GPIO_IRQ_EDGE_FALL, flashData.sys.autoResetEnable);

  vmuTimerStopBuzzer();
  vmuTimerRefreshRtc();

  settingsRestrictBoardOptions();

  controllerConfigureAxes();
  controllerClampSavedThresholds();
  controllerSetupInputs();
  controllerResetInputHistory();
  mapleInitReplies();

  // a negative interval keeps the period fixed, however long the callback takes
  if (settingsEitherSlotIs(PERIPHERAL_RUMBLE)) {
    rumbleTimerRunning = add_repeating_timer_us(-RUMBLE_TIMER_INTERVAL_US, rumbleUpdateMotorTimer, NULL, &rumbleTimer);
  }

  mapleTransportInit(BOARD_MAPLE_A);
  vmuLcdStartPageNumber();
  vmuLcdStartCalibrationWarning(controllerNeedsCalibration());
  vmuTimerStartupBeep();
  multicore_launch_core1(mapleCore1Entry);

  while (true) {
    vmuTimerApplyPendingBuzzer();
    vmuTimerPollRtc();

    runMenuIfComboHeld();
    requestPageChangeIfComboHeld();

    controllerCheckTurbo();

    vmuApplyPendingPageChange();
    vmuLcdUpdatePageNumber();
    settingsFlushPendingToFlash();

    // do not switch pages if VMU writeback is incomplete
    if (vmuHasDirtySectors()) {
      vmuFlushOneDirtySector();
    } else {
      vmuActivatePageAfterFlush();
    }

    if (settingsEitherSlotIs(PERIPHERAL_VMU)) {
      vmuLcdRenderPending();
    }

    vmuLcdUpdateCalibrationWarning();

    tight_loop_contents();
  }
}

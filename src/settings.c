#include "settings.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"
#include <string.h>

FlashSettings flashData = {0};

// MaplePad page colors, matched to the editor swatches; not VMU root colors
const uint16_t vmuDefaultColors[8] = {
    0xf800, // red
    0xfc00, // orange
    0xffe0, // yellow
    0xcfe0, // chartreuse
    0x0300, // emerald
    0x03bf, // azure
    0x681f, // indigo
    0x7813  // purple
};

static bool flashDataDirty = false; // core 0 only
static uint8_t settingsPage[FLASH_PAGE_SIZE] __attribute__((aligned(4)));

void settingsLoad(void)
{
  memcpy(&flashData, (const uint8_t *)XIP_BASE + SETTINGS_FLASH_OFFSET, sizeof(flashData));

  if (flashData.sys.version == CURRENT_FW_VERSION) {
    AxisSettings *axes[] = {&flashData.analog.x, &flashData.analog.y, &flashData.analog.x2, &flashData.analog.y2, &flashData.analog.l, &flashData.analog.r};

    for (int i = 0; i < 6; i++) {
      AxisSettings *axis = axes[i];

      if (axis->threshold < 1 || axis->threshold > 99) {
        axis->threshold = 50;
        settingsMarkDirty();
      }

      if (axis->deadzoneInner + axis->deadzoneOuter > 99) {
        axis->deadzoneInner = 5;
        axis->deadzoneOuter = 5;
        settingsMarkDirty();
      }

      if (axis->deadzoneShape > AXIS_AXIAL || axis->deadzoneMode > AXIS_SNAP || axis->sensitivity >= AXIS_SENSITIVITY_COUNT || axis->gate >= AXIS_GATE_COUNT || axis->gateMode > AXIS_GATE_CLAMP) {
        axis->deadzoneShape = AXIS_RADIAL;
        axis->deadzoneMode = AXIS_SCALE;
        axis->sensitivity = AXIS_LINEAR;
        axis->gate = AXIS_GATE_CIRCLE;
        axis->gateMode = AXIS_GATE_SCALE;
        settingsMarkDirty();
      }
    }

    // earlier development builds left these settings empty; keep any chosen palettes
    for (int page = 0; page < 8; page++) {
      VmuPalette *saved = &flashData.vmu.vmu[page];

      if (saved->palette == PALETTE_COLOR && saved->color.word == 0 && saved->gColor1.word == 0 && saved->gColor2.word == 0) {
        saved->color.word = vmuDefaultColors[page];
        saved->gColor1.word = 0xf800; // pepper
        saved->gColor2.word = 0xfc00;
        saved->gradDir = GRAD_E;
        saved->gradAnimDir = GRAD_E;
        settingsMarkDirty();
      }
    }

    if (flashData.sys.deviceType != DEVICE_HKT_7700 && flashData.sys.deviceType != DEVICE_HKT_7300 && flashData.sys.deviceType != DEVICE_PANTHER_DC && flashData.sys.deviceType != DEVICE_HKT_7500 && flashData.sys.deviceType != DEVICE_POPN_MUSIC) {
      flashData.sys.deviceType = DEVICE_HKT_7700;
      settingsMarkDirty();
    }

    if (flashData.sys.slot1PeriphType >= PERIPHERAL_COUNT) {
      flashData.sys.slot1PeriphType = PERIPHERAL_NONE;
      settingsMarkDirty();
    }

    if (flashData.sys.slot2PeriphType >= PERIPHERAL_COUNT || (flashData.sys.slot2PeriphType != PERIPHERAL_NONE && flashData.sys.slot2PeriphType == flashData.sys.slot1PeriphType)) {
      flashData.sys.slot2PeriphType = PERIPHERAL_NONE;
      settingsMarkDirty();
    }

    if (flashData.sys.micGain < 8 || flashData.sys.micGain > 32 || (flashData.sys.micGain & 1u)) {
      flashData.sys.micGain = 16;
      settingsMarkDirty();
    }

    if (flashData.sys.startupBeepMode >= STARTUP_BEEP_MODE_COUNT) {
      flashData.sys.startupBeepMode = STARTUP_BEEP_ALWAYS;
      settingsMarkDirty();
    }

    if (flashData.vmu.showNumber >= VMU_NUMBER_MODE_COUNT) {
      flashData.vmu.showNumber = VMU_NUMBER_ALWAYS;
      settingsMarkDirty();
    }

    settingsRestrictBoardOptions();

    // reporting requires acquisition, including when loading a saved settings page
    if (!(flashData.sys.stick2Enable & 0x01u) && (flashData.sys.stick2Enable & 0x10u)) {
      flashData.sys.stick2Enable &= (uint8_t)~0x10u;
      settingsMarkDirty();
    }

    if (flashData.sys.menuCombo >= MENU_COMBO_COUNT) {
      flashData.sys.menuCombo = MENU_COMBO_X_Y_START;
      settingsMarkDirty();
    }

    if (flashData.sys.pageButtonCombo >= PAGE_COMBO_COUNT) {
      flashData.sys.pageButtonCombo = PAGE_COMBO_START_LR;
      settingsMarkDirty();
    }

    if (flashData.sys.menuComboTimer250ms < 2 || flashData.sys.menuComboTimer250ms > 40) {
      flashData.sys.menuComboTimer250ms = 7;
      settingsMarkDirty();
    }

    if (flashData.sys.autoResetTimer2s == 0) {
      flashData.sys.autoResetTimer2s = 50;
      settingsMarkDirty();
    }

    if (flashData.sys.turboRate < 1 || flashData.sys.turboRate > 60) {
      flashData.sys.turboRate = 10;
      settingsMarkDirty();
    }

    if (flashData.sys.socdMode >= SOCD_COUNT) {
      flashData.sys.socdMode = SOCD_OFF;
      settingsMarkDirty();
    }

    if (flashData.sys.arcadePriority >= PRIORITY_COUNT || flashData.sys.twinPriority >= PRIORITY_COUNT) {
      flashData.sys.arcadePriority = PRIORITY_STICK;
      flashData.sys.twinPriority = PRIORITY_STICK;
      settingsMarkDirty();
    }
  }
}

bool settingsEitherSlotIs(uint8_t peripheral)
{
  return flashData.sys.slot1PeriphType == peripheral || flashData.sys.slot2PeriphType == peripheral;
}

void settingsMarkDirty(void)
{
  flashDataDirty = true;
}

void settingsFlushPendingToFlash(void)
{
  if (flashDataDirty) {
    flashDataDirty = false;
    settingsWriteFlash();
  }
}

void settingsWriteFlash(void)
{
  memcpy(settingsPage, &flashData, sizeof(flashData));

  // menu redraws read the flash-backed font; keep their IRQ out until XIP is restored
  uint interruptState = save_and_disable_interrupts();
  flash_range_erase(SETTINGS_FLASH_OFFSET, FLASH_SECTOR_SIZE);
  flash_range_program(SETTINGS_FLASH_OFFSET, settingsPage, FLASH_PAGE_SIZE);
  restore_interrupts(interruptState);
}

void settingsApplyDefaultsIfNeeded(bool resetSettings, uint8_t detectedOledType)
{
  if (!resetSettings && flashData.sys.version == CURRENT_FW_VERSION && !flashData.sys.firstBoot) {
    return;
  }

  // old settings have a different layout; never interpret or migrate them
  memset(&flashData, 0, sizeof(flashData));
  flashData.sys.deviceType = DEVICE_HKT_7700;
  flashData.sys.turboRate = 10;
  flashData.vmu.currentPage = 1;
  flashData.vmu.showNumber = VMU_NUMBER_ALWAYS;

  for (int page = 0; page < 8; page++) {
    flashData.vmu.vmu[page].palette = PALETTE_COLOR;
    flashData.vmu.vmu[page].color.word = vmuDefaultColors[page];
    flashData.vmu.vmu[page].gColor1.word = 0xf800; // pepper
    flashData.vmu.vmu[page].gColor2.word = 0xfc00;
    flashData.vmu.vmu[page].gradDir = GRAD_E;
    flashData.vmu.vmu[page].animType = ANIM_GRADIENT;
    flashData.vmu.vmu[page].gradAnimDir = GRAD_E;
    flashData.vmu.vmu[page].plasmaType = PLASMA_GRADIENT;
    flashData.vmu.vmu[page].lcdInvert = 0;
  }

  flashData.sys.stick2Enable = 0x00u; // acquisition and capability reporting default off
  flashData.sys.arcadeAnalog = 0;
  flashData.sys.arcadePriority = PRIORITY_STICK;
  flashData.sys.twinAnalog = 0;
  flashData.sys.twinPriority = PRIORITY_STICK;
  flashData.sys.slot1PeriphType = PERIPHERAL_NONE;
  flashData.sys.slot2PeriphType = PERIPHERAL_NONE;
  flashData.sys.micGain = 32;
  flashData.sys.beepEnable = 1;
  flashData.sys.startupBeep = 0;
  flashData.sys.startupBeepMode = STARTUP_BEEP_ALWAYS;
  flashData.sys.pageButtonEnable = 1;
  flashData.sys.pageComboEnable = 1;
  flashData.sys.pageButtonCombo = PAGE_COMBO_START_LR;
  flashData.sys.inGameMenuEnable = 1;
  flashData.sys.menuCombo = MENU_COMBO_X_Y_START;
  flashData.sys.menuComboTimer250ms = 7; // 1750ms
  flashData.analog.x.min = 0x000;
  flashData.analog.x.center = 0x800;
  flashData.analog.x.max = 0xfff;
  flashData.analog.y.min = 0x000;
  flashData.analog.y.center = 0x800;
  flashData.analog.y.max = 0xfff;
  flashData.analog.x2.min = 0x000;
  flashData.analog.x2.center = 0x800;
  flashData.analog.x2.max = 0xfff;
  flashData.analog.y2.min = 0x000;
  flashData.analog.y2.center = 0x800;
  flashData.analog.y2.max = 0xfff;
  flashData.analog.l.min = 0x000;
  flashData.analog.l.max = 0xfff;
  flashData.analog.r.min = 0x000;
  flashData.analog.r.max = 0xfff;

  // paired shaping is stored on each axis; X and L supply the shared choices
  AxisSettings *axes[] = {&flashData.analog.x, &flashData.analog.y, &flashData.analog.x2, &flashData.analog.y2, &flashData.analog.l, &flashData.analog.r};

  for (int i = 0; i < 6; i++) {
    axes[i]->deadzoneInner = 5;
    axes[i]->deadzoneOuter = 5;
    axes[i]->deadzoneShape = AXIS_RADIAL;
    axes[i]->deadzoneMode = AXIS_SCALE;
    axes[i]->sensitivity = AXIS_LINEAR;
    axes[i]->gate = AXIS_GATE_CIRCLE;
    axes[i]->gateMode = AXIS_GATE_SCALE;
    axes[i]->threshold = 50;
  }

  flashData.sys.autoResetTimer2s = 50; // 100s
  flashData.sys.oledType = detectedOledType;
  flashData.sys.version = CURRENT_FW_VERSION;
  flashData.sys.firstBoot = 0;
  settingsWriteFlash();
}

// apply board restrictions to saved choices before acquisition or menu previews
void settingsRestrictBoardOptions(void)
{
#if PICO_RP2040 || PICO_RP2350A
  if (flashData.sys.deviceType == DEVICE_PANTHER_DC) {
    flashData.sys.deviceType = DEVICE_HKT_7700;
    settingsMarkDirty();
  }

  if (flashData.sys.stick2Enable || flashData.sys.twinAnalog) {
    flashData.sys.stick2Enable = 0;
    flashData.sys.twinAnalog = 0;
    settingsMarkDirty();
  }
#endif
}

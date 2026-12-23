#include "board.h"

#include "controller.h"
#include "hardware/adc.h"
#include "maple/maple_frame.h"
#include "maple/reply.h"
#include "pico/stdlib.h"
#include "settings.h"
#include "vmu/vmu.h"

#include <axes/axes.h>
#include <string.h>

// readable identity payloads and the optional capability bits, not a wire packet
typedef struct ControllerPersonality {
  PacketDeviceInfo info;
  PacketAllDeviceInfo allInfo;
  uint32_t secondStickAxes;
} ControllerPersonality;

#include "controllers/hkt7300.h"
#include "controllers/hkt7500.h"
#include "controllers/hkt7700.h"
#include "controllers/panther.h"
#include "controllers/popn.h"

ButtonInfo buttonInfos[NUM_BUTTONS] = {
    {BOARD_BUTTON_A, 0x0004},
    {BOARD_BUTTON_B, 0x0002},
    {BOARD_BUTTON_X, 0x0400},
    {BOARD_BUTTON_Y, 0x0200},
    {BOARD_BUTTON_UP, 0x0010},
    {BOARD_BUTTON_DOWN, 0x0020},
    {BOARD_BUTTON_LEFT, 0x0040},
    {BOARD_BUTTON_RIGHT, 0x0080},
    {BOARD_BUTTON_START, 0x0008},
    {BOARD_BUTTON_C, 0x0001},
    {BOARD_BUTTON_Z, 0x0100},
    {BOARD_BUTTON_D, 0x0800},
    {BOARD_BUTTON_UP2, 0x1000},
    {BOARD_BUTTON_DOWN2, 0x2000},
    {BOARD_BUTTON_LEFT2, 0x4000},
    {BOARD_BUTTON_RIGHT2, 0x8000}};

const int controllerStickInputs[2][2] = {
    {BOARD_ADC_STICK_X_INPUT, BOARD_ADC_STICK_Y_INPUT},
#if PICO_RP2350 && !PICO_RP2350A
    {BOARD_ADC_STICK_X2_INPUT, BOARD_ADC_STICK_Y2_INPUT}
#else
    {-1, -1} // no second ADC pair on RP2040 or RP2350A
#endif
};

static FInfoPacket InfoPacket;
static FAllInfoPacket AllInfoPacket;
static FControllerPacket ControllerPacket;
static uint16_t controllerButtons;
// core 0 stamps the last controller activity from the INPUT_ACT interrupt; core 1 reads it
static uint32_t lastInputMs;

// core 0 publishes assignments; only MCU reset clears them, not menu entry or exit
static uint32_t turboButtons;
static uint32_t turboSample, turboHeld;
static uint64_t turboSampleSince;
static bool turboResample = true;
static const uint16_t turboEligible = 0x0f07; // A/B/C/X/Y/Z/D, no Start or directions

// core 1 owns the previous raw directions and the winner of each opposing pair
static uint16_t socdPrevious;
static uint16_t socdWinner[4];

// physical sampling requirements, independent of the identity's advertised axes
static struct
{
  bool stick1;
  bool stick2;
  bool triggers;
} controllerAcquisition;

static struct axes_stick_transform stickTransforms[2];
static struct axes_trigger_transform triggerTransforms[2];
static bool digitalSticks[2];
static int stickThresholds[2];
static int triggerThreshold;
uint8_t controllerThresholdMax[2];

static uint16_t controllerFilterSocd(uint16_t pressed);
static uint8_t controllerThresholdLimit(const struct axes_stick_transform *transform);
static uint8_t controllerAddress(void);
static int controllerCalibratedAxis(uint16_t sample, const struct axes_axis *axis);
static void buildInfoPacket(const PacketDeviceInfo *info, uint32_t functionData);
static void buildAllInfoPacket(const PacketAllDeviceInfo *allInfo, uint32_t functionData);
static void controllerReadInputsAndBuildCondition(MapleReply *reply);

void controllerSetupInputs(void)
{
#if PICO_RP2040 || PICO_RP2350A
  // release the shared pins before assigning the selected personality's roles
  for (uint pin = BOARD_ADC_FIRST_GPIO; pin <= BOARD_ADC_LAST_GPIO; pin++) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_disable_pulls(pin);
  }

  for (int i = NUM_COMMON_BUTTONS; i < NUM_BUTTONS; i++) {
    buttonInfos[i].pin = -1;
  }

  switch (flashData.sys.deviceType) {
  case DEVICE_HKT_7300:
    buttonInfos[BUTTON_Z].pin = BOARD_BUTTON_Z;
    buttonInfos[BUTTON_C].pin = BOARD_BUTTON_C;
    break;

  case DEVICE_POPN_MUSIC:
    buttonInfos[BUTTON_C].pin = BOARD_BUTTON_C;
    break;

  case DEVICE_HKT_7500:
    buttonInfos[BUTTON_D].pin = BOARD_BUTTON_D;
    buttonInfos[BUTTON_UP2].pin = BOARD_BUTTON_UP2;
    buttonInfos[BUTTON_DOWN2].pin = BOARD_BUTTON_DOWN2;
    buttonInfos[BUTTON_LEFT2].pin = BOARD_BUTTON_LEFT2;
    buttonInfos[BUTTON_RIGHT2].pin = BOARD_BUTTON_RIGHT2;
    break;
  }

  if (flashData.sys.deviceType == DEVICE_HKT_7700 || (flashData.sys.deviceType == DEVICE_HKT_7300 && flashData.sys.arcadeAnalog)) {
    adc_gpio_init(BOARD_ADC_FIRST_GPIO + BOARD_ADC_STICK_X_INPUT);
    adc_gpio_init(BOARD_ADC_FIRST_GPIO + BOARD_ADC_STICK_Y_INPUT);
  }

  if (flashData.sys.deviceType == DEVICE_HKT_7700) {
    adc_gpio_init(BOARD_ADC_FIRST_GPIO + BOARD_ADC_TRIGGER_L_INPUT);
    adc_gpio_init(BOARD_ADC_FIRST_GPIO + BOARD_ADC_TRIGGER_R_INPUT);
  }
#else
  for (uint pin = BOARD_ADC_FIRST_GPIO; pin <= BOARD_ADC_LAST_GPIO; pin++) {
    adc_gpio_init(pin);
  }
#endif

  for (int i = 0; i < NUM_BUTTONS; i++) {
    if (buttonInfos[i].pin < 0) {
      continue;
    }

    gpio_init(buttonInfos[i].pin);
    gpio_set_dir(buttonInfos[i].pin, false);
    gpio_pull_up(buttonInfos[i].pin);
  }

  if (BOARD_TURBO_BUTTON >= 0) {
    gpio_init(BOARD_TURBO_BUTTON);
    gpio_set_dir(BOARD_TURBO_BUTTON, false);
    gpio_pull_up(BOARD_TURBO_BUTTON);
  }
}

// derive cached transforms only while Maple is stopped
void controllerConfigureAxes(void)
{
  // keep acquisition separate from DeviceInfo capability reporting
  controllerAcquisition.stick1 = false;
  controllerAcquisition.stick2 = false;
  controllerAcquisition.triggers = false;

  switch (flashData.sys.deviceType) {
  case DEVICE_HKT_7700:
    controllerAcquisition.stick1 = true;
    controllerAcquisition.stick2 = (flashData.sys.stick2Enable & STICK2_ACQUIRE) != 0;
    controllerAcquisition.triggers = true;
    break;

  case DEVICE_PANTHER_DC:
    controllerAcquisition.stick1 = true;
    controllerAcquisition.stick2 = true;
    controllerAcquisition.triggers = true;
    break;

  case DEVICE_HKT_7300:
    controllerAcquisition.stick1 = flashData.sys.arcadeAnalog;
    break;

  case DEVICE_HKT_7500:
    controllerAcquisition.stick1 = flashData.sys.twinAnalog;
    controllerAcquisition.stick2 = flashData.sys.twinAnalog;
    break;

  default:
    break;
  }

#if PICO_RP2040 || PICO_RP2350A
  controllerAcquisition.stick2 = false;

  if (flashData.sys.deviceType == DEVICE_HKT_7500) {
    controllerAcquisition.stick1 = false;
  }
#endif

  AxisSettings *stickAxes[2][2] = {
      {&flashData.analog.x, &flashData.analog.y},
      {&flashData.analog.x2, &flashData.analog.y2}};
  const AxisSettings *triggerAxes[2] = {&flashData.analog.l, &flashData.analog.r};

  for (int stick = 0; stick < 2; stick++) {
    AxisSettings *x = stickAxes[stick][0];
    AxisSettings *y = stickAxes[stick][1];
    struct axes_stick_shaping shaping = {0};
    shaping.deadzone_inner = (AXES_FULL_SCALE * x->deadzoneInner + 50) / 100;
    shaping.deadzone_outer = (AXES_FULL_SCALE * x->deadzoneOuter + 50) / 100;
    shaping.deadzone_mode_inner = x->deadzoneMode == AXIS_SNAP ? AXES_DEADZONE_MODE_SNAP : AXES_DEADZONE_MODE_SCALE;
    shaping.deadzone_mode_outer = shaping.deadzone_mode_inner;
    shaping.deadzone_shape = x->deadzoneShape == AXIS_AXIAL ? AXES_DEADZONE_SHAPE_AXIAL : AXES_DEADZONE_SHAPE_RADIAL;
    shaping.response_gamma = AXES_GAMMA_LINEAR;

    if (x->sensitivity == AXIS_AGGRESSIVE) {
      shaping.response_gamma = AXES_GAMMA_EAGER;
    } else if (x->sensitivity == AXIS_RELAXED) {
      shaping.response_gamma = AXES_GAMMA_RELAXED;
    }

    shaping.gate_shape = AXES_GATE_SHAPE_NONE;

    if (x->gate == AXIS_GATE_CIRCLE) {
      shaping.gate_shape = AXES_GATE_SHAPE_CIRCLE;
    } else if (x->gate == AXIS_GATE_SQUARE) {
      shaping.gate_shape = AXES_GATE_SHAPE_OCTAGON;
      shaping.gate_corner = AXES_OCTAGON_SQUARE;
    }

    shaping.gate_mode = x->gateMode == AXIS_GATE_CLAMP ? AXES_GATE_MODE_CLAMP : AXES_GATE_MODE_SCALE;

    struct axes_stick_calibration calibration;
    calibration.rest_x = x->center;
    calibration.rest_y = y->center;
    calibration.min_x = x->min;
    calibration.min_y = y->min;
    calibration.max_x = x->max;
    calibration.max_y = y->max;
    calibration.invert_x = x->invert != 0;
    calibration.invert_y = y->invert != 0;
    calibration.swap_xy = false; // MaplePad swaps after physical-axis inversion
    axes_stick_derive(&stickTransforms[stick], &calibration, &shaping);

    digitalSticks[stick] = x->mode ||
                           (flashData.sys.deviceType == DEVICE_HKT_7300 && flashData.sys.arcadeAnalog && stick == 0) ||
                           (flashData.sys.deviceType == DEVICE_HKT_7500 && flashData.sys.twinAnalog);
  }

  triggerThreshold = (AXES_FULL_SCALE * flashData.analog.l.threshold + 50) / 100;

  for (int trigger = 0; trigger < 2; trigger++) {
    const AxisSettings *axis = triggerAxes[trigger];
    struct axes_trigger_shaping shaping = {0};
    shaping.deadzone_inner = (AXES_FULL_SCALE * flashData.analog.l.deadzoneInner + 50) / 100;
    shaping.deadzone_outer = (AXES_FULL_SCALE * flashData.analog.l.deadzoneOuter + 50) / 100;
    shaping.deadzone_mode_inner = flashData.analog.l.deadzoneMode == AXIS_SNAP ? AXES_DEADZONE_MODE_SNAP : AXES_DEADZONE_MODE_SCALE;
    shaping.deadzone_mode_outer = shaping.deadzone_mode_inner;
    shaping.response_gamma = AXES_GAMMA_LINEAR;

    if (flashData.analog.l.sensitivity == AXIS_AGGRESSIVE) {
      shaping.response_gamma = AXES_GAMMA_EAGER;
    } else if (flashData.analog.l.sensitivity == AXIS_RELAXED) {
      shaping.response_gamma = AXES_GAMMA_RELAXED;
    }

    struct axes_trigger_calibration calibration;
    calibration.rest = axis->invert ? axis->max : axis->min;
    calibration.pressed = axis->invert ? axis->min : axis->max;

    if (axis->min >= axis->max) {
      calibration.pressed = calibration.rest;
    }

    axes_trigger_derive(&triggerTransforms[trigger], &calibration, &shaping);
  }
}

// derived shape limits are available now; save their allowed threshold and cache it
void controllerClampSavedThresholds(void)
{
  AxisSettings *stickAxes[2][2] = {
      {&flashData.analog.x, &flashData.analog.y},
      {&flashData.analog.x2, &flashData.analog.y2}};

  for (int stick = 0; stick < 2; stick++) {
    AxisSettings *x = stickAxes[stick][0];
    AxisSettings *y = stickAxes[stick][1];
    // cap the saved percentage without changing any shaping choices
    controllerThresholdMax[stick] = controllerThresholdLimit(&stickTransforms[stick]);
    const int maximum = controllerThresholdMax[stick] ? controllerThresholdMax[stick] : 1;
    int threshold = x->threshold ? x->threshold : 50;

    if (threshold > maximum) {
      threshold = maximum;
    }

    if (x->threshold != threshold) {
      x->threshold = threshold;
      y->threshold = threshold;
      settingsMarkDirty();
    }

    stickThresholds[stick] = (AXES_FULL_SCALE * threshold + 50) / 100;
  }
}

void controllerResetInputHistory(void)
{
  socdPrevious = 0;
  memset(socdWinner, 0, sizeof(socdWinner));
  turboResample = true;
}

void controllerInitReplies(void)
{
  // rebuild the fixed identity replies at boot and after leaving the menu
  const ControllerPersonality *personality;

  switch (flashData.sys.deviceType) {
  // match settingsLoad's fallback for an unknown identity
  default:
  case DEVICE_HKT_7700:
    personality = &hkt7700Personality;
    break;

  case DEVICE_HKT_7300:
    personality = &hkt7300Personality;
    break;

  case DEVICE_HKT_7500:
    personality = &hkt7500Personality;
    break;

  case DEVICE_PANTHER_DC:
    personality = &pantherDcPersonality;
    break;

  case DEVICE_POPN_MUSIC:
    personality = &popnMusicPersonality;
    break;
  }

  // resolve optional axes before constructing either reply
  uint32_t functionData = personality->info.FuncData[0];

#if PICO_RP2350 && !PICO_RP2350A
  if ((flashData.sys.stick2Enable & (STICK2_ACQUIRE | STICK2_REPORT)) == (STICK2_ACQUIRE | STICK2_REPORT)) {
    functionData |= personality->secondStickAxes;
  }
#endif

  // only acquire buttons advertised by this identity
  controllerButtons = (uint16_t)functionData;
  buildInfoPacket(&personality->info, functionData);
  buildAllInfoPacket(&personality->allInfo, functionData);

  ControllerPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  ControllerPacket.Header.Destination = ADDRESS_DREAMCAST;
  ControllerPacket.Header.Origin = controllerAddress();
  ControllerPacket.Header.NumWords = sizeof(ControllerPacket.Controller) / 4u;
  ControllerPacket.Controller.Condition = FUNC_CONTROLLER;
  ControllerPacket.Controller.ButtonsHigh = 0u;
  ControllerPacket.Controller.ButtonsLow = 0u;
  ControllerPacket.Controller.LeftTrigger = 0u;
  ControllerPacket.Controller.RightTrigger = 0u;
  ControllerPacket.Controller.JoyX = MAPLE_AXIS_CENTER;
  ControllerPacket.Controller.JoyY = MAPLE_AXIS_CENTER;
  ControllerPacket.Controller.JoyX2 = MAPLE_AXIS_CENTER;
  ControllerPacket.Controller.JoyY2 = MAPLE_AXIS_CENTER;
}

bool controllerExecuteRequest(const MapleRequest *request, MapleReply *reply)
{
  switch (request->header.Command) {
  case CMD_DEVICE_REQUEST:
    reply->frame = (uint8_t *)&InfoPacket;
    reply->length = sizeof(InfoPacket);
    return true;

  case CMD_ALL_STATUS_REQUEST:
    reply->frame = (uint8_t *)&AllInfoPacket;
    reply->length = MAPLE_FRAME_BYTES(AllInfoPacket.Header.NumWords);
    return true;

  case CMD_RESET_DEVICE:
    mapleReplyAck(reply, controllerAddress());
    return true;

  case CMD_GET_CONDITION:
    if (request->function != FUNC_CONTROLLER) {
      return false;
    }

    controllerReadInputsAndBuildCondition(reply);
    return true;

  // a host response is not a request; do not generate another response
  case CMD_RESPOND_DEVICE_STATUS:
  case CMD_RESPOND_ALL_DEVICE_STATUS:
  case CMD_RESPOND_DATA_TRANSFER:
  case CMD_RESPOND_COMMAND_ACK:
    return false;

  default:
    return false;
  }
}

static void controllerReadInputsAndBuildCondition(MapleReply *reply)
{
  // Maple buttons are active low, just like the physical inputs
  uint buttons = 0x0000FFFF;

  for (int i = 0; i < NUM_BUTTONS; i++) {
    if (buttonInfos[i].pin >= 0 && (controllerButtons & buttonInfos[i].mapleMask) && !gpio_get(buttonInfos[i].pin)) {
      buttons &= ~buttonInfos[i].mapleMask;
    }
  }

  // reset every poll so disabled or uncalibrated pairs cannot retain old positions
  ControllerPacket.Controller.LeftTrigger = 0u;
  ControllerPacket.Controller.RightTrigger = 0u;
  ControllerPacket.Controller.JoyX = MAPLE_AXIS_CENTER;
  ControllerPacket.Controller.JoyY = MAPLE_AXIS_CENTER;
  ControllerPacket.Controller.JoyX2 = MAPLE_AXIS_CENTER;
  ControllerPacket.Controller.JoyY2 = MAPLE_AXIS_CENTER;

  if (controllerAcquisition.stick1 && flashData.analog.x.calibrated && flashData.analog.y.calibrated) {
    adc_select_input(BOARD_ADC_STICK_X_INPUT);
    const uint16_t xRead = adc_read();

    adc_select_input(BOARD_ADC_STICK_Y_INPUT);
    const uint16_t yRead = adc_read();
    controllerScaleStick(xRead, yRead, 0, &ControllerPacket.Controller.JoyX, &ControllerPacket.Controller.JoyY, false);
  }

  if (controllerAcquisition.stick2 && flashData.analog.x2.calibrated && flashData.analog.y2.calibrated) {
    adc_select_input(controllerStickInputs[1][0]);
    const uint16_t x2Read = adc_read();

    adc_select_input(controllerStickInputs[1][1]);
    const uint16_t y2Read = adc_read();
    controllerScaleStick(x2Read, y2Read, 1, &ControllerPacket.Controller.JoyX2, &ControllerPacket.Controller.JoyY2, false);
  }

  if (controllerAcquisition.triggers && flashData.analog.l.calibrated && flashData.analog.r.calibrated) {
    adc_select_input(BOARD_ADC_TRIGGER_L_INPUT);
    const uint16_t lRead = adc_read();
    ControllerPacket.Controller.LeftTrigger = controllerScaleTrigger(lRead, 0, false);

    adc_select_input(BOARD_ADC_TRIGGER_R_INPUT);
    const uint16_t rRead = adc_read();
    ControllerPacket.Controller.RightTrigger = controllerScaleTrigger(rRead, 1, false);

    // sticks were swapped by their paired mapper; swap the triggers once here
    if (flashData.analog.swapLR) {
      uint8_t temp = ControllerPacket.Controller.LeftTrigger;
      ControllerPacket.Controller.LeftTrigger = ControllerPacket.Controller.RightTrigger;
      ControllerPacket.Controller.RightTrigger = temp;
    }
  }

  // digital identities keep neutral analog bytes; the acquired sticks drive directions
  const bool arcade = flashData.sys.deviceType == DEVICE_HKT_7300 && flashData.sys.arcadeAnalog;
  const bool twin = flashData.sys.deviceType == DEVICE_HKT_7500 && flashData.sys.twinAnalog;

  if (arcade || twin) {
    const uint8_t priority = arcade ? flashData.sys.arcadePriority : flashData.sys.twinPriority;
    const uint8_t first = controllerMergeDpad((~buttons >> 4) & 0x0f,
                                              ControllerPacket.Controller.JoyX,
                                              ControllerPacket.Controller.JoyY,
                                              priority);
    buttons = (buttons & ~0x00f0u) | ((uint)(~first & 0x0f) << 4);
    ControllerPacket.Controller.JoyX = MAPLE_AXIS_CENTER;
    ControllerPacket.Controller.JoyY = MAPLE_AXIS_CENTER;

    if (twin) {
      const uint8_t second = controllerMergeDpad((~buttons >> 12) & 0x0f,
                                                 ControllerPacket.Controller.JoyX2,
                                                 ControllerPacket.Controller.JoyY2,
                                                 priority);
      buttons = (buttons & ~0xf000u) | ((uint)(~second & 0x0f) << 12);
      ControllerPacket.Controller.JoyX2 = MAPLE_AXIS_CENTER;
      ControllerPacket.Controller.JoyY2 = MAPLE_AXIS_CENTER;
    }
  }

  uint16_t pressed = controllerFilterSocd((uint16_t)~buttons);

  if (flashData.sys.turboButtonEnable && BOARD_TURBO_BUTTON >= 0) {
    // a free-running 50% duty clock, independent of GetCondition cadence
    // the modifier changes assignments on core 0; it never overrides firing here
    const uint32_t microseconds = to_us_since_boot(get_absolute_time()) % 1000000u;
    const uint32_t phase = (microseconds * flashData.sys.turboRate) % 1000000u;

    if (phase >= 500000u) {
      pressed &= ~__atomic_load_n(&turboButtons, __ATOMIC_RELAXED);
    }
  }

  const uint16_t reportedButtons = (uint16_t)~pressed;
  ControllerPacket.Controller.ButtonsHigh = (uint8_t)(reportedButtons >> 8);
  ControllerPacket.Controller.ButtonsLow = (uint8_t)reportedButtons;

  // report the reset button combo once the configured idle time expires
  if (flashData.sys.autoResetEnable) {
    const bool stick1Moved = ControllerPacket.Controller.JoyX != MAPLE_AXIS_CENTER || ControllerPacket.Controller.JoyY != MAPLE_AXIS_CENTER;
    const bool stick2Moved = controllerAcquisition.stick2 && (ControllerPacket.Controller.JoyX2 != MAPLE_AXIS_CENTER || ControllerPacket.Controller.JoyY2 != MAPLE_AXIS_CENTER);
    const bool triggerPressed = ControllerPacket.Controller.LeftTrigger || ControllerPacket.Controller.RightTrigger;

    // driving INPUT_ACT low fires core 0's interrupt, which restamps lastInputMs
    if (buttons != 0xffff || stick1Moved || stick2Moved || triggerPressed) {
      gpio_set_dir(BOARD_INPUT_ACT, GPIO_OUT);
    }

    // wrap-safe: unsigned subtraction stays correct across the 49-day millisecond rollover
    const uint32_t idleMs = to_ms_since_boot(get_absolute_time()) - __atomic_load_n(&lastInputMs, __ATOMIC_RELAXED);

    if (idleMs >= flashData.sys.autoResetTimer2s * 2000u) {
      // soft reset: A+B+X+Y+Start; the low byte holds every button but C, d-pad included
      ControllerPacket.Controller.ButtonsHigh = 0xf9u;
      ControllerPacket.Controller.ButtonsLow = 0x01u;
      gpio_set_dir(BOARD_INPUT_ACT, GPIO_OUT);
    }
  }

  // during a VMU page cycle, omit the VMU address for six controller polls
  ControllerPacket.Header.Origin = controllerAddress();

  if (vmuAdvanceHotswapPoll()) {
    if (flashData.sys.slot1PeriphType == PERIPHERAL_VMU) {
      ControllerPacket.Header.Origin &= (uint8_t)~ADDRESS_SLOT1;
    }

    if (flashData.sys.slot2PeriphType == PERIPHERAL_VMU) {
      ControllerPacket.Header.Origin &= (uint8_t)~ADDRESS_SLOT2;
    }
  }

  reply->frame = (uint8_t *)&ControllerPacket;
  reply->length = sizeof(ControllerPacket);
  vmuNoteControllerPoll();
}

void controllerCheckTurbo(void)
{
  if (BOARD_TURBO_BUTTON < 0) {
    return;
  }

  uint32_t sample = 0;

  for (int button = 0; button < NUM_PRIMARY_BUTTONS; button++) {
    if (buttonInfos[button].pin >= 0 && (buttonInfos[button].mapleMask & turboEligible) && !gpio_get(buttonInfos[button].pin)) {
      sample |= buttonInfos[button].mapleMask;
    }
  }

  if (!gpio_get(BOARD_TURBO_BUTTON)) {
    sample |= 0x10000u;
  }

  const uint64_t now = to_us_since_boot(get_absolute_time());

  if (turboResample) {
    // don't interpret buttons used in the menu as new assignment presses
    turboHeld = sample;
    turboResample = false;
  }

  if (sample != turboSample) {
    turboSample = sample;
    turboSampleSince = now;
  }

  if (now - turboSampleSince < 20000) {
    return;
  }

  const uint32_t newlyPressed = sample & ~turboHeld & turboEligible;

  if (newlyPressed && flashData.sys.turboButtonEnable && (sample & 0x10000u)) {
    const uint32_t enabled = __atomic_load_n(&turboButtons, __ATOMIC_RELAXED);
    __atomic_store_n(&turboButtons, enabled ^ newlyPressed, __ATOMIC_RELAXED);
  }

  turboHeld = sample;
}

void controllerSoftResetIrq(void)
{
  if (gpio_get_irq_event_mask(BOARD_INPUT_ACT) & GPIO_IRQ_EDGE_FALL) {
    gpio_acknowledge_irq(BOARD_INPUT_ACT, GPIO_IRQ_EDGE_FALL);
    gpio_set_dir(BOARD_INPUT_ACT, GPIO_IN); // deassert input_act pin

    __atomic_store_n(&lastInputMs, to_ms_since_boot(get_absolute_time()), __ATOMIC_RELAXED);
  }
}

void controllerResetActivityTimer(void)
{
  __atomic_store_n(&lastInputMs, to_ms_since_boot(get_absolute_time()), __ATOMIC_RELAXED);
}

static uint16_t controllerFilterSocd(uint16_t pressed)
{
  if (!flashData.sys.socdEnable || flashData.sys.socdMode == SOCD_OFF || flashData.sys.deviceType == DEVICE_POPN_MUSIC) {
    return pressed;
  }

  const uint16_t raw = pressed;
  const uint16_t firstDirection[4] = {0x0010, 0x0040, 0x1000, 0x4000}; // Up1, Left1, Up2, Left2

  for (int axis = 0; axis < 4; axis++) {
    const uint16_t first = firstDirection[axis];
    const uint16_t second = first << 1;
    const uint16_t pair = first | second;
    const uint16_t held = raw & pair;
    const uint16_t previous = socdPrevious & pair;

    if (held != pair) {
      // releasing the winner immediately hands control to the remaining direction
      socdWinner[axis] = held;
      continue;
    }

    switch (flashData.sys.socdMode) {
    case SOCD_NEUTRAL:
      socdWinner[axis] = 0;
      break;

    case SOCD_NEUTRAL_UP:
      socdWinner[axis] = axis % 2 == 0 ? first : 0;
      break;

    case SOCD_FIRST_WIN:
    case SOCD_LAST_WIN:
      if (!previous) {
        socdWinner[axis] = 0; // both arrived in this sample, so neither has priority
      } else if (previous != pair) {
        socdWinner[axis] = flashData.sys.socdMode == SOCD_FIRST_WIN ? previous : pair ^ previous;
      }

      break;

    default:
      break;
    }

    pressed = (pressed & ~pair) | socdWinner[axis];
  }

  socdPrevious = raw;
  return pressed;
}

// check eight full-deflection points on a nominal round gate, only during setup
// axial zones and square/clamp gates can leave less than 100% shaped travel
static uint8_t controllerThresholdLimit(const struct axes_stick_transform *transform)
{
  if (!transform->axis[0].scale || !transform->axis[1].scale) {
    return 99; // calibration still needs doing; don't discard the saved choice
  }

  const int directions[8][2] = {
      {4096, 0}, {2896, 2896}, {0, 4096}, {-2896, 2896}, {-4096, 0}, {-2896, -2896}, {0, -4096}, {2896, -2896}};
  const int extentX = transform->axis[0].clamp_hi - transform->axis[0].zero;
  const int extentY = transform->axis[1].clamp_hi - transform->axis[1].zero;
  int maximum = 99;

  for (int direction = 0; direction < 8; direction++) {
    const int rawX = transform->axis[0].zero + directions[direction][0] * extentX / 4096;
    const int rawY = transform->axis[1].zero + directions[direction][1] * extentY / 4096;
    int16_t x, y;
    axes_stick_apply(transform, rawX, rawY, &x, &y);
    int radius = (AXES_FULL_SCALE * maximum + 50) / 100;

    while (maximum && radius * radius > x * x + y * y) {
      maximum--;
      radius = (AXES_FULL_SCALE * maximum + 50) / 100;
    }
  }

  return maximum;
}

static uint8_t controllerAddress(void)
{
  return ADDRESS_CONTROLLER | (flashData.sys.slot1PeriphType != PERIPHERAL_NONE ? ADDRESS_SLOT1 : 0u) |
         (flashData.sys.slot2PeriphType != PERIPHERAL_NONE ? ADDRESS_SLOT2 : 0u);
}

void controllerScaleStick(uint16_t rawX, uint16_t rawY, unsigned int stick,
                          uint8_t *x, uint8_t *y, bool thresholdPreview)
{
  const struct axes_stick_transform *transform = &stickTransforms[stick];

  if (!transform->axis[0].scale || !transform->axis[1].scale) {
    *x = MAPLE_AXIS_CENTER;
    *y = MAPLE_AXIS_CENTER;
    return;
  }

  int16_t shapedX, shapedY;
  axes_stick_apply(transform, rawX, rawY, &shapedX, &shapedY);

  if (digitalSticks[stick]) {
    const int radiusSquared = shapedX * shapedX + shapedY * shapedY;

    if (radiusSquared >= stickThresholds[stick] * stickThresholds[stick]) {
      // eight equal sectors; tan(22.5 degrees) is approximately 1697/4096
      // diagonals activate both axes, cardinals activate just their nearest axis
      const int absX = shapedX < 0 ? -shapedX : shapedX;
      const int absY = shapedY < 0 ? -shapedY : shapedY;
      if (absX * 4096 > absY * 1697) {
        shapedX = shapedX < 0 ? -4096 : 4096;
      } else {
        shapedX = 0;
      }

      if (absY * 4096 > absX * 1697) {
        shapedY = shapedY < 0 ? -4096 : 4096;
      } else {
        shapedY = 0;
      }
    } else if (!thresholdPreview) {
      shapedX = 0;
      shapedY = 0;
    }
  }

  // Maple has 128 steps below center and 127 above; round only at the wire boundary
  const int xMagnitude = shapedX < 0 ? -shapedX : shapedX;
  const int yMagnitude = shapedY < 0 ? -shapedY : shapedY;
  const int xSteps = shapedX < 0 ? 128 : 127;
  const int ySteps = shapedY < 0 ? 128 : 127;
  const int xOffset = (xMagnitude * xSteps + AXES_FULL_SCALE / 2) / AXES_FULL_SCALE;
  const int yOffset = (yMagnitude * ySteps + AXES_FULL_SCALE / 2) / AXES_FULL_SCALE;
  *x = shapedX < 0 ? 128 - xOffset : 128 + xOffset;
  *y = shapedY < 0 ? 128 - yOffset : 128 + yOffset;

  if (stick == 0 ? flashData.analog.swapXY : flashData.analog.swapXY2) {
    uint8_t temp = *x;
    *x = *y;
    *y = temp;
  }
}

uint8_t controllerScaleTrigger(uint16_t sample, unsigned int trigger, bool thresholdPreview)
{
  int value = axes_trigger_apply(&triggerTransforms[trigger], sample);

  if (flashData.analog.l.mode) {
    if (value >= triggerThreshold && triggerTransforms[trigger].axis.scale) {
      value = AXES_FULL_SCALE;
    } else if (!thresholdPreview) {
      value = 0;
    }
  }

  return (value * 255 + AXES_FULL_SCALE / 2) / AXES_FULL_SCALE;
}

uint8_t controllerMergeDpad(uint8_t physical, uint8_t x, uint8_t y, uint8_t priority)
{
  uint8_t stick = 0;

  if (y == 0) {
    stick |= 1; // Up
  }

  if (y == 255) {
    stick |= 2; // Down
  }

  if (x == 0) {
    stick |= 4; // Left
  }

  if (x == 255) {
    stick |= 8; // Right
  }

  if (priority == PRIORITY_STICK) {
    return stick ? stick : physical;
  }

  if (priority == PRIORITY_DPAD) {
    return physical ? physical : stick;
  }

  return physical | stick;
}

// match the pinned Pickaxes raw mapping for preview classification, before shaping
// its derived scale is Q15
static int controllerCalibratedAxis(uint16_t sample, const struct axes_axis *axis)
{
  int raw = sample;

  if (raw < axis->clamp_lo) {
    raw = axis->clamp_lo;
  }

  if (raw > axis->clamp_hi) {
    raw = axis->clamp_hi;
  }

  return ((raw - axis->zero) * axis->scale) >> 15;
}

enum ControllerZone controllerStickZone(uint16_t rawX, uint16_t rawY, unsigned int stick)
{
  const struct axes_stick_transform *transform = &stickTransforms[stick];

  if (!transform->axis[0].scale || !transform->axis[1].scale) {
    return CONTROLLER_ZONE_INNER;
  }

  const int x = controllerCalibratedAxis(rawX, &transform->axis[0]);
  const int y = controllerCalibratedAxis(rawY, &transform->axis[1]);
  const AxisSettings *axis = stick == 0 ? &flashData.analog.x : &flashData.analog.x2;
  const int innerRadius = (AXES_FULL_SCALE * axis->deadzoneInner + 50) / 100;
  const int outerRadius = AXES_FULL_SCALE - (AXES_FULL_SCALE * axis->deadzoneOuter + 50) / 100;

  if (transform->deadzone_shape == AXES_DEADZONE_SHAPE_AXIAL) {
    const int absX = x < 0 ? -x : x;
    const int absY = y < 0 ? -y : y;

    if (absX <= innerRadius && absY <= innerRadius) {
      return CONTROLLER_ZONE_INNER;
    }

    if (absX >= outerRadius || absY >= outerRadius) {
      return CONTROLLER_ZONE_OUTER;
    }

    return CONTROLLER_ZONE_ACTIVE;
  }

  const int radiusSquared = x * x + y * y;

  if (radiusSquared <= transform->inner_sq) {
    return CONTROLLER_ZONE_INNER;
  }

  if (radiusSquared >= outerRadius * outerRadius) {
    return CONTROLLER_ZONE_OUTER;
  }

  return CONTROLLER_ZONE_ACTIVE;
}

enum ControllerZone controllerTriggerZone(uint16_t sample, unsigned int trigger)
{
  const struct axes_trigger_transform *transform = &triggerTransforms[trigger];
  const int value = controllerCalibratedAxis(sample, &transform->axis);

  if (value <= transform->snap_zero) {
    return CONTROLLER_ZONE_INNER;
  }

  if (value >= transform->snap_full) {
    return CONTROLLER_ZONE_OUTER;
  }

  return CONTROLLER_ZONE_ACTIVE;
}

static void buildInfoPacket(const PacketDeviceInfo *info, uint32_t functionData)
{
  InfoPacket.Header.Command = CMD_RESPOND_DEVICE_STATUS;
  InfoPacket.Header.Destination = ADDRESS_DREAMCAST;
  InfoPacket.Header.Origin = controllerAddress();
  InfoPacket.Header.NumWords = sizeof(InfoPacket.Info) / 4u;
  InfoPacket.Info = *info;
  InfoPacket.Info.FuncData[0] = functionData;
  mapleReplyEncodeInfoMetadata(&InfoPacket.Info, sizeof(InfoPacket.Info));
}

static void buildAllInfoPacket(const PacketAllDeviceInfo *allInfo, uint32_t functionData)
{
  AllInfoPacket.Header.Command = CMD_RESPOND_ALL_DEVICE_STATUS;
  AllInfoPacket.Header.Destination = ADDRESS_DREAMCAST;
  AllInfoPacket.Header.Origin = controllerAddress();
  AllInfoPacket.Header.NumWords = (sizeof(PacketDeviceInfo) + FREE_DEVICE_STATUS_BYTES) / 4u;
  AllInfoPacket.Info = *allInfo;
  AllInfoPacket.Info.Device.FuncData[0] = functionData;
  mapleReplyEncodeInfoMetadata(&AllInfoPacket.Info, AllInfoPacket.Header.NumWords * 4u);
}

bool controllerNeedsCalibration(void)
{
  return (controllerAcquisition.stick1 && (!flashData.analog.x.calibrated || !flashData.analog.y.calibrated)) ||
         (controllerAcquisition.stick2 && (!flashData.analog.x2.calibrated || !flashData.analog.y2.calibrated)) ||
         (controllerAcquisition.triggers && (!flashData.analog.l.calibrated || !flashData.analog.r.calibrated));
}

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// retain the settings sector at slot 9. The settings bytes use the 2.0 layout
#define FLASH_OFFSET (128u * 1024u)
#define SETTINGS_FLASH_OFFSET (FLASH_OFFSET * 9u)

#define VER_2_0 0x0du // the public VMU Manager recognizes 2.0 by this value, so it must not change
#define CURRENT_FW_VERSION VER_2_0

enum DeviceType {
  DEVICE_HKT_7700 = 0,
  DEVICE_HKT_7300 = 1,
  DEVICE_HKT_7500 = 2,
  DEVICE_PANTHER_DC = 3,
  DEVICE_POPN_MUSIC = 4,
  DEVICE_COUNT
};

enum PeripheralType {
  PERIPHERAL_NONE = 0,
  PERIPHERAL_VMU = 1,
  PERIPHERAL_RUMBLE = 2,
  PERIPHERAL_MICROPHONE = 3,
  PERIPHERAL_COUNT
};

enum MenuCombo {
  MENU_COMBO_X_Y_START = 0,
  MENU_COMBO_A_B_X_Y,
  MENU_COMBO_DOWN_A_X,
  MENU_COMBO_COUNT
};

enum PageCombo {
  PAGE_COMBO_START_LR = 0,
  PAGE_COMBO_START_UD,
  PAGE_COMBO_A_X_LR,
  PAGE_COMBO_ABXY_LR,
  PAGE_COMBO_COUNT
};

enum AxisDeadzoneShape {
  AXIS_RADIAL,
  AXIS_AXIAL
};

enum DpadPriority {
  PRIORITY_STICK,
  PRIORITY_DPAD,
  PRIORITY_COMBINE,
  PRIORITY_COUNT
};

enum SocdMode {
  SOCD_OFF,
  SOCD_NEUTRAL,
  SOCD_NEUTRAL_UP,
  SOCD_LAST_WIN,
  SOCD_FIRST_WIN,
  SOCD_COUNT
};

enum AxisDeadzoneMode {
  AXIS_SCALE,
  AXIS_SNAP
};

enum AxisSensitivity {
  AXIS_LINEAR,
  AXIS_AGGRESSIVE,
  AXIS_RELAXED,
  AXIS_SENSITIVITY_COUNT
};

enum AxisGate {
  AXIS_GATE_NONE,
  AXIS_GATE_CIRCLE,
  AXIS_GATE_SQUARE,
  AXIS_GATE_COUNT
};

enum AxisGateMode {
  AXIS_GATE_SCALE,
  AXIS_GATE_CLAMP
};

// SystemSettings.stick2Enable bits
#define STICK2_ACQUIRE 0x01u // read X2/Y2 and send them over Maple
#define STICK2_REPORT 0x10u  // also advertise axes 5/6 in DeviceInfo; needs STICK2_ACQUIRE

enum OledType {
  OLED_MONO_SSD1306 = 0,
  OLED_COLOR_SSD1331 = 1
};

// some typedefs to tidy up packed flash settings

typedef struct __attribute__((packed)) {
  uint8_t version;
  uint8_t firstBoot;
  uint8_t cpuType; // rp2040, rp2350a, rp2350b

  uint8_t deviceType;      // DeviceType, kept as one byte in flash
  uint8_t slot1PeriphType; // PeripheralType: 0 - none, 1 - VMU, 2 - rumble, 3 - mic
  uint8_t slot2PeriphType; // PeripheralType: 0 - none, 1 - VMU, 2 - rumble, 3 - mic
  uint8_t micGain;
  uint8_t beepEnable; // VMU buzzer, whichever slot holds the VMU
  uint8_t startupBeep;
  uint8_t startupBeepMode; // StartupBeepMode

  uint8_t stick2Enable;   // STICK2_ACQUIRE and STICK2_REPORT bits
  uint8_t arcadeAnalog;   // HKT-7300: Stick 1 drives the d-pad
  uint8_t arcadePriority; // DpadPriority
  uint8_t twinAnalog;     // HKT-7500: both sticks drive their respective d-pads
  uint8_t twinPriority;   // DpadPriority, applied independently to each d-pad

  uint8_t pageButtonEnable; // enables dedicated page cycle GPIO
  uint8_t pageComboEnable;  // enables the in-game page cycle combo
  uint8_t pageButtonCombo;  // select different page cycle button combos. Start + L/R, Start + U/D, A+X+L/R, ABXY + L/R

  uint8_t inGameMenuEnable;
  uint8_t menuCombo;           // select different menu button combos. X+Y+Start, A+B+X+Y, Down+A+X
  uint8_t menuComboTimer250ms; // 250ms units, 2..40 (500..10000ms)

  uint8_t autoResetEnable;
  uint8_t autoResetTimer2s;

  uint8_t socdEnable;
  uint8_t socdMode; // Off (don't filter), Neutral (L + R = None & U + D = None), Neutral/Up (L + R = None & U + D = U), Last Win (L -> R = R), First Win (L -> R = L)

  uint8_t turboButtonEnable; // enables the turbo assignment button and output pulses
  uint8_t turboRate;         // Hz, 1..60

  uint8_t oledType; // OledType, detected at every startup
  uint8_t oledFlip;

} SystemSettings;

typedef struct __attribute__((packed)) {
  uint16_t center; // raw 12-bit
  uint16_t min;
  uint16_t max;
  uint8_t deadzoneInner; // whole percent; inner + outer must stay below 100
  uint8_t deadzoneOuter; // whole percent; stick widths are shared by X/Y
  uint8_t deadzoneShape; // AxisDeadzoneShape, shared by X/Y
  uint8_t deadzoneMode;  // AxisDeadzoneMode, both boundaries; shared by X/Y or L/R
  uint8_t sensitivity;   // AxisSensitivity, shared by X/Y or L/R
  uint8_t gate;          // AxisGate, sticks only
  uint8_t gateMode;      // AxisGateMode, sticks only
  uint8_t invert;
  uint8_t mode;      // analog or digital
  uint8_t threshold; // digital mode, 1..99 percent of shaped deflection; shared by X/Y or L/R
  uint8_t calibrated;

} AxisSettings;

_Static_assert(sizeof(AxisSettings) == 17, "each axis uses seventeen settings bytes");
_Static_assert(offsetof(AxisSettings, center) == 0 && offsetof(AxisSettings, min) == 2 &&
                   offsetof(AxisSettings, max) == 4,
               "calibration fields are packed 16-bit values");

typedef struct __attribute__((packed)) {
  AxisSettings x;
  AxisSettings y;
  uint8_t swapXY;
  AxisSettings x2;
  AxisSettings y2;
  uint8_t swapXY2;
  AxisSettings l;
  AxisSettings r;
  uint8_t swapLR;

} AnalogSettings;

typedef union {
  uint8_t bytes[2];
  uint16_t word;

} VmuColor;

enum VmuNumberMode {
  VMU_NUMBER_ALWAYS,
  VMU_NUMBER_ON_CHANGE,
  VMU_NUMBER_NEVER,
  VMU_NUMBER_MODE_COUNT
};

enum StartupBeepMode {
  STARTUP_BEEP_ALWAYS,
  STARTUP_BEEP_RANDOM,
  STARTUP_BEEP_MODE_COUNT
};

enum PaletteType {
  PALETTE_COLOR,
  PALETTE_GRADIENT,
  PALETTE_ANIMATED,
  PALETTE_LCD,
  PALETTE_LCD_INVERT
};

enum PaletteAnim {
  ANIM_GRADIENT,
  ANIM_PLASMA,
  ANIM_RAINBOW
};

enum PlasmaType {
  PLASMA_GRADIENT,
  PLASMA_COOL,
  PLASMA_WARM,
  PLASMA_MONO,
  PLASMA_RAINBOW
};

enum GradientDir {
  GRAD_N,
  GRAD_S,
  GRAD_E,
  GRAD_W,
  GRAD_NW,
  GRAD_NE,
  GRAD_SW,
  GRAD_SE
};

typedef struct __attribute__((packed)) {
  uint8_t palette;
  VmuColor color;
  VmuColor gColor1;
  VmuColor gColor2;
  uint8_t gradDir;
  uint8_t animType;
  uint8_t gradAnimDir;
  uint8_t plasmaType;
  uint8_t lcdInvert; // retain the choice while another palette is selected

} VmuPalette;

_Static_assert(sizeof(VmuPalette) == 12, "each VMU palette uses twelve settings bytes");

typedef struct __attribute__((packed)) {
  uint8_t currentPage;
  VmuPalette vmu[8];  // 8 virtual VMUs
  uint8_t showNumber; // VmuNumberMode

} VmuSettings;

typedef union {
  uint8_t raw[256];

  struct {
    SystemSettings sys;
    AnalogSettings analog;
    VmuSettings vmu;
  };
} FlashSettings;

_Static_assert(sizeof(FlashSettings) == 256u, "settings must fit one flash page");
_Static_assert(offsetof(FlashSettings, vmu.showNumber) == 231u, "mono page-number setting follows existing palettes");
_Static_assert(offsetof(FlashSettings, sys.version) == 0u && offsetof(FlashSettings, sys.firstBoot) == 1u,
               "2.0 settings version and first-boot offsets");
_Static_assert(offsetof(FlashSettings, sys.deviceType) == 3u, "controller type flash offset changed");
_Static_assert(offsetof(FlashSettings, sys.slot1PeriphType) == 4u &&
                   offsetof(FlashSettings, sys.slot2PeriphType) == 5u &&
                   offsetof(FlashSettings, sys.micGain) == 6u &&
                   offsetof(FlashSettings, sys.beepEnable) == 7u &&
                   offsetof(FlashSettings, sys.stick2Enable) == 10u &&
                   offsetof(FlashSettings, sys.pageComboEnable) == 16u,
               "slot, microphone, beep, second-stick and page combo flash offsets changed");

extern FlashSettings flashData;
extern const uint16_t vmuDefaultColors[8];

// copies the settings page from flash into flashData and corrects invalid choices
void settingsLoad(void);

// core 0, Maple stopped: discard saved features unavailable on this processor
void settingsRestrictBoardOptions(void);

// erases and programs the settings sector now, with interrupts disabled; core 0 only, Maple stopped
void settingsWriteFlash(void);

// on first boot, an unknown layout or resetSettings: every setting and palette goes back to
// its default and flash is written. VMU saves aren't touched
void settingsApplyDefaultsIfNeeded(bool resetSettings, uint8_t detectedOledType);

// queue a write for the next settingsFlushPendingToFlash call
void settingsMarkDirty(void);

// writes flash only if something called settingsMarkDirty; core 0 main loop
void settingsFlushPendingToFlash(void);

// true when either peripheral slot holds this PeripheralType
bool settingsEitherSlotIs(uint8_t peripheral);

// menu navigation, calibration and persisted settings

#include "menu.h"
#include "controller.h"
#include "settings.h"
#include "display/ssd1306.h"
#include "display/ssd1331.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "board.h"
#include "display/display.h"
#include "display/font.h"
#include "hardware/adc.h"
#include "hardware/structs/sysinfo.h"
#include "vmu/vmu.h"
#include "vmu/vmu_lcd.h"
#include "vmu/vmu_timer.h"

typedef struct Menu Menu;

typedef struct PaletteSwatch {
  char name[16];
  uint16_t color;
  uint16_t color2;
} PaletteSwatch;

typedef struct ButtonTestInputs {
  bool pressed[NUM_BUTTONS];
  uint16_t raw[6]; // X, Y, X2, Y2, L, R
} ButtonTestInputs;

typedef struct AxisPreview {
  uint8_t output[2];
  enum ControllerZone zone[2];
} AxisPreview;

enum MenuEntryType {
  SUBMENU,
  TOGGLE,
  FUNCTION,
  INERT,
  ADJUSTABLE
};

enum {
  CONFIG_TEST,
  CONFIG_CALIBRATE,
  CONFIG_DEADZONES,
  CONFIG_MODE,
  CONFIG_MODE_VALUE,
  CONFIG_THRESHOLD,
  CONFIG_SENSITIVITY,
  CONFIG_SENSITIVITY_VALUE,
  CONFIG_GATE,
  CONFIG_GATE_MODE,
  CONFIG_INVERT1,
  CONFIG_INVERT2,
  CONFIG_SWAP,
  CONFIG_BACK,
  CONFIG_COUNT
};

enum {
  DEADZONE_INNER,
  DEADZONE_OUTER,
  DEADZONE_SHAPE,
  DEADZONE_SHAPE_VALUE,
  DEADZONE_MODE,
  DEADZONE_MODE_VALUE,
  DEADZONE_BACK,
  DEADZONE_COUNT
};

enum {
  TRIGGER_INNER,
  TRIGGER_OUTER,
  TRIGGER_MODE,
  TRIGGER_MODE_VALUE,
  TRIGGER_BACK,
  TRIGGER_COUNT
};

enum {
  SETTING_IN_GAME_MENU,
  SETTING_PAGE_SWAP,
  SETTING_TURBO,
  SETTING_SOCD,
  SETTING_AUTO_RESET,
  SETTING_OLED,
  SETTING_STATUS,
  SETTING_BACK,
  SETTING_COUNT
};

enum {
  OLED_MENU_TYPE,
  OLED_MENU_FLIP,
  OLED_MENU_VMU_NUMBER,
  OLED_MENU_VMU_NUMBER_VALUE,
  OLED_MENU_BACK,
  OLED_MENU_COUNT
};

enum {
  STATUS_MCU,
  STATUS_VERSION,
  STATUS_DATE,
  STATUS_TIME,
  STATUS_SET_TIME,
  STATUS_NO_RTC,
  STATUS_BACK,
  STATUS_COUNT
};

enum {
  IN_GAME_ENABLE,
  IN_GAME_COMBO,
  IN_GAME_COMBO_VALUE,
  IN_GAME_HOLD,
  IN_GAME_HOLD_VALUE,
  IN_GAME_BACK,
  IN_GAME_COUNT
};

enum {
  PAGE_BUTTON,
  PAGE_COMBO_ENABLE,
  PAGE_COMBO,
  PAGE_COMBO_VALUE,
  PAGE_BACK,
  PAGE_COUNT
};

enum {
  AUTO_RESET_ENABLE,
  AUTO_RESET_TIMEOUT,
  AUTO_RESET_TIMEOUT_VALUE,
  AUTO_RESET_BACK,
  AUTO_RESET_COUNT
};

enum {
  TYPE_DEVICE,
  TYPE_VALUE,
  TYPE_STICK2,
  TYPE_STICK2_REPORT,
  TYPE_ARCADE_ANALOG,
  TYPE_ARCADE_PRIORITY,
  TYPE_ARCADE_PRIORITY_VALUE,
  TYPE_TWIN_ANALOG,
  TYPE_TWIN_PRIORITY,
  TYPE_TWIN_PRIORITY_VALUE,
  TYPE_BACK,
  TYPE_COUNT
};

enum {
  TURBO_ENABLE,
  TURBO_RATE,
  TURBO_RATE_VALUE,
  TURBO_BACK,
  TURBO_COUNT
};

enum {
  SOCD_ENABLE,
  SOCD_MODE,
  SOCD_MODE_VALUE,
  SOCD_BACK,
  SOCD_MENU_COUNT
};

enum {
  PERIPH_SLOT1,
  PERIPH_VALUE1,
  PERIPH_PALETTE1,
  PERIPH_BEEP1,
  PERIPH_MIC1,
  PERIPH_SLOT2,
  PERIPH_VALUE2,
  PERIPH_PALETTE2,
  PERIPH_BEEP2,
  PERIPH_MIC2,
  PERIPH_BACK,
  PERIPH_COUNT
};

enum {
  MIC_GAIN,
  MIC_GAIN_VALUE,
  MIC_BACK,
  MIC_MENU_COUNT
};

enum {
  BEEP_ENABLE,
  BEEP_STARTUP,
  BEEP_MODE,
  BEEP_MODE_VALUE,
  BEEP_BACK,
  BEEP_MENU_COUNT
};

enum {
  CAL_STICK1,
  CAL_STICK2,
  CAL_TRIGGERS,
  CAL_BACK,
  CAL_COUNT
};

enum DateTimeField {
  DATE_MONTH,
  DATE_DAY,
  DATE_YEAR,
  TIME_HOUR,
  TIME_MINUTE,
  TIME_SECOND
};

struct Menu {
  char name[24]; // room for descriptive labels and a trailing value
  enum MenuEntryType type;
  bool visible;    // present in the layout, independent of the scroll window
  bool selectable; // whether the cursor can reach this row, as in tv_menu
  bool selected;
  bool on;
  bool enabled; // whether the selected entry's action can run
  int (*run)(Menu *self);
};

static void refreshPaletteEntries(void);
static void drawPaletteEditor(void);
static int editVmuPalette(Menu *self);
static int mapRounded(float value, float inputMin, float inputMax, int outputMin, int outputMax);
static void drawButtonTestDpad(int x, int y, uint8_t pressed, bool round, uint16_t activeColor);
static void readButtonTestInputs(ButtonTestInputs *inputs);
static void drawButtonTest(const ButtonTestInputs *inputs);
static int runButtonTest(Menu *self);
static int calibrateStick(Menu *self);
static int calibrateTriggers(Menu *self);
static int saveAndExit(Menu *self);
static int doNothing(Menu *self);
static int openMainMenu(Menu *self);
static int openCalibrationMenu(Menu *self);
static int openStickMenu(Menu *self);
static int openTriggerMenu(Menu *self);
static int openDeadzoneMenu(Menu *self);
static int closeDeadzoneMenu(Menu *self);
static int adjustAxisOption(Menu *self);
static void recordStickPosition(uint8_t x, uint8_t y);
static void drawStickTest(unsigned int input, uint16_t rawX, uint16_t rawY, uint8_t x, uint8_t y);
static int runStickTest(Menu *self);
static void readAxisPreview(bool triggers, unsigned int input, bool threshold, AxisPreview *preview);
static void drawDeadzoneEditor(bool triggers, unsigned int input, bool outer, bool threshold, const AxisPreview *preview);
static int editDeadzone(Menu *self);
static void drawDateTimeEditor(const RtcDateTime *date, int selected);
static void adjustDateTime(RtcDateTime *date, int field, int step);
static int editDateTime(Menu *self);
static int openPeripheralMenu(Menu *self);
static int openSettingsMenu(Menu *self);
static int openDeviceIdentityMenu(Menu *self);
static int openOledMenu(Menu *self);
static int openStatusMenu(Menu *self);
static int openInGameMenuSettings(Menu *self);
static int openPageSwapMenu(Menu *self);
static int openAutoresetMenu(Menu *self);
static int adjustSystemOption(Menu *self);
static int openMicMenu(Menu *self);
static int openBeepMenu(Menu *self);
static int openTurboMenu(Menu *self);
static int openSocdMenu(Menu *self);
static int cyclePeripheral(Menu *self);
static int cycleControllerIdentity(Menu *self);
static int toggleOledFlip(Menu *self);
static int toggleOption(Menu *self);
static void copySettingsToMenu(void);
static void copyMenuSettingsToRam(void);
static void refreshSelectedEntry(void);
static void refreshMenuLabelsAndVisibility(void);
static void adjustMenuScroll(void);
static void moveMenuSelection(int direction);
static void redrawMenu(void);
static bool redrawMenuTimerCallback(struct repeating_timer *t);
static void pollRtcAndRefreshMenuClock(void);
static void repeatSystemAdjustment(Menu *entry);

// keep the current 96-pixel menu centered on the wider monochrome display
#define MENU_X_OFFSET (DISPLAY_COLOR ? 0 : 16)

static uint32_t flipLockout;
static struct repeating_timer redrawTimer;

// redrawMenuTimerCallback runs in a timer interrupt on core 0 and only draws while this is set
static bool menuRedrawEnabled = true;

static void setMenuRedraw(bool enabled)
{
  __atomic_store_n(&menuRedrawEnabled, enabled, __ATOMIC_RELAXED);
}

static uint16_t color = 0x0000;
static bool calibrateStick2;

// left to right, top to bottom, matching palette.txt and the picker mockups
static const PaletteSwatch paletteSwatches[2][24] = {
    {{"red", 0xf800, 0xf800},
     {"orange", 0xfc00, 0xfc00},
     {"goldenrod", 0xfe20, 0xfe20},
     {"yellow", 0xffe0, 0xffe0},
     {"chartreuse", 0xcfe0, 0xcfe0},
     {"olive", 0x6c64, 0x6c64},
     {"emerald", 0x0300, 0x0300},
     {"green", 0x07e0, 0x07e0},
     {"mint", 0x77f5, 0x77f5},
     {"cyan", 0x07ff, 0x07ff},
     {"skyblue", 0x065f, 0x065f},
     {"azure", 0x03bf, 0x03bf},
     {"blue", 0x013f, 0x013f},
     {"denim", 0x4c75, 0x4c75},
     {"periwinkle", 0x7c1f, 0x7c1f},
     {"indigo", 0x681f, 0x681f},
     {"lilac", 0xb43f, 0xb43f},
     {"violet", 0xba5f, 0xba5f},
     {"purple", 0x7813, 0x7813},
     {"magenta", 0xf81f, 0xf81f},
     {"pink", 0xfcdc, 0xfcdc},
     {"salmon", 0xfbcc, 0xfbcc},
     {"cream", 0xfe73, 0xfe73},
     {"white", 0xffff, 0xffff}},
    {{"pepper", 0xf800, 0xfc00},
     {"condiment", 0xf800, 0xffe0},
     {"tomato", 0xf800, 0x07e0},
     {"laos", 0xf800, 0x013f},
     {"anaglyph", 0xf800, 0x07ff},
     {"onion", 0xf800, 0xf81f},
     {"bergamot", 0xffe0, 0xfc00},
     {"lemonlime", 0xffe0, 0x07e0},
     {"corn", 0xffe0, 0x0300},
     {"iris", 0xffe0, 0x013f},
     {"macaw", 0x07ff, 0xffe0},
     {"wario", 0xffe0, 0xf81f},
     {"cubscout", 0x013f, 0xfc00},
     {"peacock", 0x013f, 0x07e0},
     {"papaya", 0x07e0, 0xfc00},
     {"acai", 0x013f, 0x681f},
     {"galaxy", 0x013f, 0xf81f},
     {"morpho", 0x013f, 0x07ff},
     {"milka", 0x7813, 0xfe73},
     {"vaporwave", 0xf81f, 0x07ff},
     {"cottoncandy", 0x07ff, 0xfcdc},
     {"matcha", 0xfe73, 0x07e0},
     {"kenya", 0x0300, 0xf800},
     {"watermelon", 0xfcdc, 0x07e0}}};

static Menu paletteEntries[4] = {
    {.name = "VMU 1", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true},
    {.name = "color", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true},
    {.name = "gradient", .type = ADJUSTABLE, .visible = false, .selectable = false, .enabled = true},
    {.name = "E", .type = ADJUSTABLE, .visible = false, .selectable = false, .enabled = true}};
static uint8_t palettePage, paletteType;
static uint8_t paletteSelection[8][2];
static uint8_t paletteIcon[128];
static bool paletteGridActive;
static uint64_t paletteNextFrame;

// each label keeps its measured text anchor and arrow edges beside its name
static const struct PaletteLabel {
  const char *name;
  int textX;
  int leftEdge;
  int rightEdge;
} paletteDirections[8] = {
    {"N", 66, 24, 39}, {"S", 66, 24, 39}, {"E", 66, 24, 38}, {"W", 68, 22, 41}, {"NW", 72, 18, 45}, {"NE", 69, 21, 42}, {"SW", 72, 18, 45}, {"SE", 69, 21, 42}},
  plasmaTypes[5] = {{"gradient", 83, 8, 54}, {"cool", 73, 18, 44}, {"warm", 76, 15, 47}, {"mono", 76, 15, 47}, {"rainbow", 83, 8, 54}};

static Menu mainMenu[] = {
    {.name = "Device Identity>", .type = SUBMENU, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = openDeviceIdentityMenu},
    {.name = "Button Test>", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = runButtonTest},
    {.name = "Calibration>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openCalibrationMenu},
    {.name = "Peripherals>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openPeripheralMenu},
    {.name = "Other Settings>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu},
    {.name = "Save & Exit", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = saveAndExit}};

static Menu calibrationMenu[CAL_COUNT] = {
    {.name = "Stick 1>", .type = SUBMENU, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = openStickMenu},
    {.name = "Stick 2>", .type = SUBMENU, .selectable = true, .enabled = true, .run = openStickMenu},
    {.name = "Triggers>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openTriggerMenu},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openMainMenu}};

static Menu stickConfig[CONFIG_COUNT] = {
    {.name = "Stick Test>", .type = FUNCTION, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = runStickTest},
    {.name = "Calibrate>", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = calibrateStick},
    {.name = "Deadzones>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openDeadzoneMenu},
    {.name = "Mode", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = " < Analog >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Threshold>", .type = FUNCTION, .enabled = true, .run = editDeadzone},
    {.name = "Sensitivity", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Linear >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Gate: Circle", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = "Gate Mode: Scale", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = "Invert X", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Invert Y", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Swap X&Y", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openCalibrationMenu}};

static Menu stick2Config[CONFIG_COUNT] = {
    {.name = "Stick Test>", .type = FUNCTION, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = runStickTest},
    {.name = "Calibrate>", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = calibrateStick},
    {.name = "Deadzones>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openDeadzoneMenu},
    {.name = "Mode", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = " < Analog >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Threshold>", .type = FUNCTION, .enabled = true, .run = editDeadzone},
    {.name = "Sensitivity", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Linear >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Gate: Circle", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = "Gate Mode: Scale", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = "Invert X", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Invert Y", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Swap X&Y", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openCalibrationMenu}};

static Menu triggerConfig[CONFIG_COUNT] = {
    {0}, // no test entry for triggers; retain the shared CONFIG indices
    {.name = "Calibrate>", .type = FUNCTION, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = calibrateTriggers},
    {.name = "Deadzones>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openDeadzoneMenu},
    {.name = "Mode", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = " < Analog >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Threshold>", .type = FUNCTION, .enabled = true, .run = editDeadzone},
    {.name = "Sensitivity", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Linear >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Gate: Circle", .type = ADJUSTABLE, .enabled = true, .run = adjustAxisOption},
    {.name = "Gate Mode: Scale", .type = ADJUSTABLE, .enabled = true, .run = adjustAxisOption},
    {.name = "Invert L", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Invert R", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Swap L&R", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openCalibrationMenu}};

static Menu stickDeadzones[DEADZONE_COUNT] = {
    {.name = "Inner Deadzone>", .type = FUNCTION, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = editDeadzone},
    {.name = "Outer Deadzone>", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = editDeadzone},
    {.name = "Deadzone Shape", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Radial >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Deadzone Mode", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Scale >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = closeDeadzoneMenu}};

static Menu stick2Deadzones[DEADZONE_COUNT] = {
    {.name = "Inner Deadzone>", .type = FUNCTION, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = editDeadzone},
    {.name = "Outer Deadzone>", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = editDeadzone},
    {.name = "Deadzone Shape", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Radial >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Deadzone Mode", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Scale >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = closeDeadzoneMenu}};

static Menu triggerDeadzones[TRIGGER_COUNT] = {
    {.name = "InnerDeadzones>", .type = FUNCTION, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = editDeadzone},
    {.name = "OuterDeadzones>", .type = FUNCTION, .visible = true, .selectable = true, .enabled = true, .run = editDeadzone},
    {.name = "Deadzone Mode", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustAxisOption},
    {.name = " < Scale >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = closeDeadzoneMenu}};

static Menu peripheralMenu[PERIPH_COUNT] = {
    {.name = "Slot 1", .type = ADJUSTABLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = cyclePeripheral},
    {.name = " < none >", .type = INERT, .visible = true, .run = doNothing},
    {.name = " Palette Editor>", .type = FUNCTION, .selectable = true, .enabled = true, .run = editVmuPalette},
    {.name = " Beep Options>", .type = SUBMENU, .enabled = true, .run = openBeepMenu},
    {.name = " Mic Settings>", .type = SUBMENU, .enabled = true, .run = openMicMenu},
    {.name = "Slot 2", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = cyclePeripheral},
    {.name = " < none >", .type = INERT, .visible = true, .run = doNothing},
    {.name = " Palette Editor>", .type = FUNCTION, .selectable = true, .enabled = true, .run = editVmuPalette},
    {.name = " Beep Options>", .type = SUBMENU, .enabled = true, .run = openBeepMenu},
    {.name = " Mic Settings>", .type = SUBMENU, .enabled = true, .run = openMicMenu},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openMainMenu}};

static Menu micMenu[MIC_MENU_COUNT] = {
    {.name = "Mic Gain", .type = ADJUSTABLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = adjustSystemOption},
    {.name = " < 16 >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openPeripheralMenu}};

static Menu beepMenu[BEEP_MENU_COUNT] = {
    {.name = "Enable Beep", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOption},
    {.name = "Startup Beep", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Beep Mode", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < Always >", .type = INERT, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openPeripheralMenu}};

// 'none' can be selected in both slots
static Menu slot1Options[PERIPHERAL_COUNT] = {
    {.name = " < none >", .type = INERT, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = doNothing},
    {.name = " < VMU >", .type = INERT, .visible = true, .selectable = true, .enabled = true, .run = doNothing},
    {.name = " < Rumble > ", .type = INERT, .visible = true, .selectable = true, .enabled = true, .run = doNothing},
    {.name = " < Microphone >", .type = INERT, .visible = true, .selectable = true, .enabled = true, .run = doNothing}};
static Menu slot2Options[PERIPHERAL_COUNT] = {
    {.name = " < none >", .type = INERT, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = doNothing},
    {.name = " < VMU >", .type = INERT, .visible = true, .selectable = true, .enabled = true, .run = doNothing},
    {.name = " < Rumble >", .type = INERT, .visible = true, .selectable = true, .enabled = true, .run = doNothing},
    {.name = " < Microphone >", .type = INERT, .visible = true, .selectable = true, .enabled = true, .run = doNothing}};

static Menu settings[SETTING_COUNT] = {
    {.name = "In-Game Menu>", .type = SUBMENU, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = openInGameMenuSettings},
    {.name = "Page Swap>", .type = SUBMENU, .enabled = true, .run = openPageSwapMenu},
    {.name = "Turbo>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openTurboMenu},
    {.name = "SOCD>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSocdMenu},
    {.name = "Autoreset>", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openAutoresetMenu},
    {.name = "OLED >", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openOledMenu},
    {.name = "Status >", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openStatusMenu},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openMainMenu}};

static Menu oledMenu[OLED_MENU_COUNT] = {
    {.name = "OLED:     SSD1331", .type = INERT, .visible = true, .run = doNothing},
    {.name = "OLED Flip", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOledFlip},
    {.name = "Show VMU #", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < Always >", .type = INERT, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu statusMenu[STATUS_COUNT] = {
    {.name = "MCU:", .type = INERT, .visible = true, .selectable = true, .selected = true, .run = doNothing},
    {.name = "Firmware:        2.0", .type = INERT, .visible = true, .selectable = true, .run = doNothing},
    {.name = "Date:  1999-09-09", .type = INERT, .run = doNothing},
    {.name = "Time:       09:09:09", .type = INERT, .run = doNothing},
    {.name = "Set Time & Date>", .type = SUBMENU, .run = editDateTime},
    {.name = "RTC not detected", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu inGameMenu[IN_GAME_COUNT] = {
    {.name = "In-GameMenu", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOption},
    {.name = "Button Combo", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustSystemOption},
    {.name = " < X+Y+Start >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Hold Time", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustSystemOption},
    {.name = " < 1750ms >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu pageSwapMenu[PAGE_COUNT] = {
    {.name = "Page Button", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOption},
    {.name = "EnableCombo", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Page Combo", .type = ADJUSTABLE, .visible = true, .selectable = true, .enabled = true, .run = adjustSystemOption},
    {.name = " < Start + L/R >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu autoResetMenu[AUTO_RESET_COUNT] = {
    {.name = "Autoreset", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOption},
    {.name = "Timeout", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < 100s >", .type = INERT, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu controllerType[TYPE_COUNT] = {
    {.name = "Controller Type", .type = ADJUSTABLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = cycleControllerIdentity},
    {.name = " < HKT-7700 >", .type = INERT, .visible = true, .run = doNothing},
    {.name = "Second Stick", .type = TOGGLE, .visible = true, .selectable = true, .enabled = true, .run = toggleOption},
    {.name = "Report S2", .type = TOGGLE, .enabled = true, .run = toggleOption},
    {.name = "Use Analog", .type = TOGGLE, .enabled = true, .run = toggleOption},
    {.name = "Priority", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < Stick >", .type = INERT, .run = doNothing},
    {.name = "Dual Analog", .type = TOGGLE, .enabled = true, .run = toggleOption},
    {.name = "Priority", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < Stick >", .type = INERT, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openMainMenu}};

static Menu turboMenu[TURBO_COUNT] = {
    {.name = "Enable Turbo", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOption},
    {.name = "Turbo Rate", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < 10Hz >", .type = INERT, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu socdMenu[SOCD_MENU_COUNT] = {
    {.name = "Enable SOCD", .type = TOGGLE, .visible = true, .selectable = true, .selected = true, .enabled = true, .run = toggleOption},
    {.name = "SOCD Mode", .type = ADJUSTABLE, .enabled = true, .run = adjustSystemOption},
    {.name = " < Off >", .type = INERT, .run = doNothing},
    {.name = "Back", .type = SUBMENU, .visible = true, .selectable = true, .enabled = true, .run = openSettingsMenu}};

static Menu *currentMenu = mainMenu;
static uint8_t currentNumEntries = sizeof(mainMenu) / sizeof(Menu);
static uint8_t selectedEntry = 0;
static uint8_t firstVisibleEntry = 0;
static uint8_t lastVisibleEntry = 4;
static int menuScrollOffset = 0;

// keep one trail for whichever stick test is open, without using the core-0 stack
#define STICK_TEST_DOTS 256

static struct
{
  uint8_t x, y;
  uint16_t color;
} stickTrail[STICK_TEST_DOTS];

static unsigned int stickTrailNext, stickTrailCount;

static uint16_t hue = 0;

void menuRun(void)
{
  currentMenu = mainMenu;
  currentNumEntries = sizeof(mainMenu) / sizeof(Menu);
  menuScrollOffset = 0;

  for (int i = 0; i < currentNumEntries; i++) {
    mainMenu[i].selected = i == 0;
  }

  copySettingsToMenu();
  pollRtcAndRefreshMenuClock();
  refreshMenuLabelsAndVisibility();
  adjustMenuScroll();

  Font = arial_11px;
  setMenuRedraw(true);
  add_repeating_timer_ms(-10, redrawMenuTimerCallback, NULL, &redrawTimer);

  while (1) {
    // selectors use one action per A/B/Left/Right press; numeric rows repeat below
    while (!gpio_get(BOARD_BUTTON_A) || !gpio_get(BOARD_BUTTON_B) || !gpio_get(BOARD_BUTTON_LEFT) || !gpio_get(BOARD_BUTTON_RIGHT)) {
      pollRtcAndRefreshMenuClock();
    }

    uint8_t pressed = 0;
    do {
      pollRtcAndRefreshMenuClock();

      for (int i = 0; i < NUM_COMMON_BUTTONS; i++) {
        pressed |= !gpio_get(buttonInfos[i].pin);
      }
    } while (!pressed);
    sleep_ms(75);

    // pause the redraw callback while changing rows, labels or the current table
    setMenuRedraw(false);

    if (!gpio_get(BOARD_BUTTON_UP)) {
      moveMenuSelection(-1);
    } else if (!gpio_get(BOARD_BUTTON_DOWN)) {
      moveMenuSelection(1);
    } else if (!gpio_get(BOARD_BUTTON_A)) {
      if (currentMenu[selectedEntry].enabled) {
        if (!currentMenu[selectedEntry].run(&currentMenu[selectedEntry])) {
          break;
        }
      }
    } else if (!gpio_get(BOARD_BUTTON_B)) {
      if (currentMenu != mainMenu) {
        // every submenu ends in Back; use its callback so cursor reset stays the same
        Menu *back = &currentMenu[currentNumEntries - 1];
        currentMenu[selectedEntry].selected = false;
        back->run(back);
      }
    } else if (!gpio_get(BOARD_BUTTON_LEFT) || !gpio_get(BOARD_BUTTON_RIGHT)) {
      Menu *entry = &currentMenu[selectedEntry];

      if (entry->enabled && entry->type == ADJUSTABLE) {
        entry->run(entry);
        refreshMenuLabelsAndVisibility();
        adjustMenuScroll();
        setMenuRedraw(true);
        repeatSystemAdjustment(entry);
        setMenuRedraw(false);
      }
    }

    refreshMenuLabelsAndVisibility();
    adjustMenuScroll();
    setMenuRedraw(true);
  }

  cancel_repeating_timer(&redrawTimer);
}

static bool redrawMenuTimerCallback(struct repeating_timer *t)
{
  static uint8_t r = 0x00;
  static uint8_t g = 0x00;
  static uint8_t b = 0x00;

  displayHsvToRgb(hue, 255, 255, &r, &g, &b);
  color = ((r & 0b11111000) << 8) | ((g & 0b11111100) << 3) | (b >> 3);

  if (hue == 1535) {
    hue = 0;
  } else {
    hue++;
  }

  if (__atomic_load_n(&menuRedrawEnabled, __ATOMIC_RELAXED)) {
    redrawMenu();
  }

  return (true);
}

static void redrawMenu(void)
{
  displayClear();

  bool moreAbove = false;
  bool moreBelow = false;

  for (int n = 0; n < currentNumEntries; n++) {
    if (currentMenu[n].visible && currentMenu[n].selectable) {
      if (n < firstVisibleEntry) {
        moreAbove = true;
      }

      if (n > lastVisibleEntry) {
        moreBelow = true;
      }
    }
  }

  int row = menuScrollOffset;

  for (int n = 0; n < currentNumEntries; n++) {
    if (!currentMenu[n].visible) {
      continue;
    }

    if (row >= 0 && row <= 4) {
      const int textY = 51 - row * 12;

      // keep the label aligned; tuck only its chevron one pixel left to fit
      if (currentMenu == triggerDeadzones && n == TRIGGER_OUTER) {
        displayPutString("OuterDeadzones", 86 + MENU_X_OFFSET, textY, color);
        displayPutStringOverlay(">", 4 + MENU_X_OFFSET, textY, color);
      } else {
        displayPutString(currentMenu[n].name, 86 + MENU_X_OFFSET, textY, color);
      }

      if (currentMenu[n].type == TOGGLE) {
        displayDrawToggle(MENU_X_OFFSET, 53 - row * 12, color, currentMenu[n].on);
      }

      if (currentMenu[n].selected) {
        displayDrawCursor(89 + MENU_X_OFFSET, 54 - row * 12, color);
      }
    }

    row++;
  }

  // centered five-by-three chevrons use the edge rows; draw last over blank font padding
  if (moreAbove) {
    displayPutLetter(50 + MENU_X_OFFSET, 61, ARIAL_CHEVRON_UP, color);
  }

  if (moreBelow) {
    displayPutLetter(50 + MENU_X_OFFSET, 0, ARIAL_CHEVRON_DOWN, color);
  }

  displayFlush();
}

static void pollRtcAndRefreshMenuClock(void)
{
  static RtcDateTime displayed;
  RtcDateTime date;

  // mono OLED and RTC share I2C; don't let the redraw timer interrupt a transfer
  const bool wasRedrawing = __atomic_load_n(&menuRedrawEnabled, __ATOMIC_RELAXED);
  setMenuRedraw(false);
  vmuTimerPollRtc();
  vmuTimerReadSnapshot(&date);

  if (date.second == displayed.second && date.minute == displayed.minute && date.hour == displayed.hour && date.day == displayed.day && date.month == displayed.month && date.year == displayed.year) {
    setMenuRedraw(wasRedrawing);
    return;
  }

  // the timer can draw these labels, but only core 0 changes their contents
  snprintf(statusMenu[STATUS_TIME].name, sizeof(statusMenu[STATUS_TIME].name), "Time:       %02u:%02u:%02u", date.hour, date.minute, date.second);
  snprintf(statusMenu[STATUS_DATE].name, sizeof(statusMenu[STATUS_DATE].name), "Date:  %04u-%02u-%02u", date.year, date.month, date.day);
  displayed = date;
  setMenuRedraw(wasRedrawing);
}

static void moveMenuSelection(int direction)
{
  int next = selectedEntry + direction;

  while (next >= 0 && next < currentNumEntries && (!currentMenu[next].visible || !currentMenu[next].selectable)) {
    next += direction;
  }

  if (next < 0 || next >= currentNumEntries) {
    return;
  }

  currentMenu[selectedEntry].selected = false;
  currentMenu[next].selected = true;
}

static void refreshSelectedEntry(void)
{
  for (int i = 0; i < currentNumEntries; i++) {
    if (currentMenu[i].selected && currentMenu[i].visible && currentMenu[i].selectable) {
      selectedEntry = i;
      return;
    }
  }

  // a conditional row may have disappeared since this menu was last open
  for (int i = 0; i < currentNumEntries; i++) {
    currentMenu[i].selected = false;
  }

  for (int i = 0; i < currentNumEntries; i++) {
    if (currentMenu[i].visible && currentMenu[i].selectable) {
      currentMenu[i].selected = true;
      selectedEntry = i;
      return;
    }
  }
}

static void adjustMenuScroll(void)
{
  refreshSelectedEntry();

  // only present rows consume space; nonselectable value rows still count
  int selectedRow = 0;
  int totalRows = 0;

  for (int i = 0; i < currentNumEntries; i++) {
    if (currentMenu[i].visible) {
      if (i == selectedEntry) {
        selectedRow = totalRows;
      }

      totalRows++;
    }
  }

  if (selectedRow + menuScrollOffset < 0) {
    menuScrollOffset = -selectedRow;
  } else if (selectedRow + menuScrollOffset > 4) {
    menuScrollOffset = 4 - selectedRow;
  }

  if (totalRows <= 5) {
    menuScrollOffset = 0;
  } else if (-menuScrollOffset > totalRows - 5) {
    menuScrollOffset = 5 - totalRows;
  }

  int row = menuScrollOffset;

  for (int i = 0; i < currentNumEntries; i++) {
    if (!currentMenu[i].visible) {
      continue;
    }

    if (row == 0) {
      firstVisibleEntry = i;
    }

    if (row >= 0 && row <= 4) {
      lastVisibleEntry = i;
    }

    row++;
  }
}

// only numeric rates repeat; selectors still require a fresh Left/Right press
static void repeatSystemAdjustment(Menu *entry)
{
  if (entry != &autoResetMenu[AUTO_RESET_TIMEOUT] && entry != &turboMenu[TURBO_RATE]) {
    return;
  }

  const bool left = !gpio_get(BOARD_BUTTON_LEFT);
  const bool right = !gpio_get(BOARD_BUTTON_RIGHT);

  if (left == right) {
    return;
  }

  const int button = left ? BOARD_BUTTON_LEFT : BOARD_BUTTON_RIGHT;
  uint64_t nextRepeat = to_us_since_boot(get_absolute_time()) + 350000;

  while (!gpio_get(button)) {
    pollRtcAndRefreshMenuClock();

    if (!gpio_get(BOARD_BUTTON_A) || !gpio_get(BOARD_BUTTON_B) || !gpio_get(BOARD_BUTTON_UP) || !gpio_get(BOARD_BUTTON_DOWN)) {
      break;
    }

    const uint64_t now = to_us_since_boot(get_absolute_time());

    if (now >= nextRepeat) {
      setMenuRedraw(false);
      adjustSystemOption(entry);
      refreshMenuLabelsAndVisibility();
      adjustMenuScroll();
      setMenuRedraw(true);
      nextRepeat = now + 100000;
    }

    sleep_ms(1);
  }
}

static void copySettingsToMenu(void)
{
  controllerType[TYPE_ARCADE_ANALOG].on = flashData.sys.arcadeAnalog;
  controllerType[TYPE_TWIN_ANALOG].on = flashData.sys.twinAnalog;
  controllerType[TYPE_STICK2].on = (flashData.sys.stick2Enable & 0x01u) != 0u;
  controllerType[TYPE_STICK2_REPORT].on = (flashData.sys.stick2Enable & 0x11u) == 0x11u;

  for (int i = 0; i < PERIPHERAL_COUNT; i++) {
    slot1Options[i].selected = i == flashData.sys.slot1PeriphType;
    slot2Options[i].selected = i == flashData.sys.slot2PeriphType;
  }

  stickConfig[CONFIG_INVERT1].on = flashData.analog.x.invert;
  stickConfig[CONFIG_INVERT2].on = flashData.analog.y.invert;
  stickConfig[CONFIG_SWAP].on = flashData.analog.swapXY;
  stickConfig[CONFIG_MODE].on = flashData.analog.x.mode;
  stick2Config[CONFIG_INVERT1].on = flashData.analog.x2.invert;
  stick2Config[CONFIG_INVERT2].on = flashData.analog.y2.invert;
  stick2Config[CONFIG_SWAP].on = flashData.analog.swapXY2;
  stick2Config[CONFIG_MODE].on = flashData.analog.x2.mode;
  triggerConfig[CONFIG_INVERT1].on = flashData.analog.l.invert;
  triggerConfig[CONFIG_INVERT2].on = flashData.analog.r.invert;
  triggerConfig[CONFIG_SWAP].on = flashData.analog.swapLR;
  triggerConfig[CONFIG_MODE].on = flashData.analog.l.mode;
  oledMenu[OLED_MENU_FLIP].on = flashData.sys.oledFlip;
  autoResetMenu[AUTO_RESET_ENABLE].on = flashData.sys.autoResetEnable;
  turboMenu[TURBO_ENABLE].on = flashData.sys.turboButtonEnable;
  socdMenu[SOCD_ENABLE].on = flashData.sys.socdEnable;
  inGameMenu[IN_GAME_ENABLE].on = flashData.sys.inGameMenuEnable;
  pageSwapMenu[PAGE_BUTTON].on = flashData.sys.pageButtonEnable;
  pageSwapMenu[PAGE_COMBO_ENABLE].on = flashData.sys.pageComboEnable;
  beepMenu[BEEP_ENABLE].on = flashData.sys.beepEnable;
  beepMenu[BEEP_STARTUP].on = flashData.sys.startupBeep;
}

static void copyMenuSettingsToRam(void)
{
  flashData.sys.arcadeAnalog = controllerType[TYPE_ARCADE_ANALOG].on;
  flashData.sys.twinAnalog = controllerType[TYPE_TWIN_ANALOG].on;
  flashData.sys.stick2Enable = controllerType[TYPE_STICK2].on;

  if (!controllerType[TYPE_STICK2].on) {
    controllerType[TYPE_STICK2_REPORT].on = false;
  }

  if (controllerType[TYPE_STICK2_REPORT].on) {
    flashData.sys.stick2Enable |= 0x10u;
  }

  for (int i = 0; i < PERIPHERAL_COUNT; i++) {
    if (slot1Options[i].selected) {
      flashData.sys.slot1PeriphType = i;
    }

    if (slot2Options[i].selected) {
      flashData.sys.slot2PeriphType = i;
    }
  }

  flashData.analog.x.invert = stickConfig[CONFIG_INVERT1].on;
  flashData.analog.y.invert = stickConfig[CONFIG_INVERT2].on;
  flashData.analog.swapXY = stickConfig[CONFIG_SWAP].on;
  flashData.analog.x.mode = stickConfig[CONFIG_MODE].on;
  flashData.analog.y.mode = stickConfig[CONFIG_MODE].on;
  flashData.analog.x2.invert = stick2Config[CONFIG_INVERT1].on;
  flashData.analog.y2.invert = stick2Config[CONFIG_INVERT2].on;
  flashData.analog.swapXY2 = stick2Config[CONFIG_SWAP].on;
  flashData.analog.x2.mode = stick2Config[CONFIG_MODE].on;
  flashData.analog.y2.mode = stick2Config[CONFIG_MODE].on;
  flashData.analog.l.invert = triggerConfig[CONFIG_INVERT1].on;
  flashData.analog.r.invert = triggerConfig[CONFIG_INVERT2].on;
  flashData.analog.swapLR = triggerConfig[CONFIG_SWAP].on;
  flashData.analog.l.mode = triggerConfig[CONFIG_MODE].on;
  flashData.analog.r.mode = triggerConfig[CONFIG_MODE].on;
  flashData.sys.oledFlip = oledMenu[OLED_MENU_FLIP].on;
  flashData.sys.autoResetEnable = autoResetMenu[AUTO_RESET_ENABLE].on;
  flashData.sys.turboButtonEnable = turboMenu[TURBO_ENABLE].on;
  flashData.sys.socdEnable = socdMenu[SOCD_ENABLE].on;
  flashData.sys.inGameMenuEnable = inGameMenu[IN_GAME_ENABLE].on;
  flashData.sys.pageButtonEnable = pageSwapMenu[PAGE_BUTTON].on;
  flashData.sys.pageComboEnable = pageSwapMenu[PAGE_COMBO_ENABLE].on;
  flashData.sys.beepEnable = beepMenu[BEEP_ENABLE].on;
  flashData.sys.startupBeep = beepMenu[BEEP_STARTUP].on;
}

static void refreshMenuLabelsAndVisibility(void)
{
  statusMenu[STATUS_DATE].visible = rtcPresent;
  statusMenu[STATUS_TIME].visible = rtcPresent;
  statusMenu[STATUS_SET_TIME].visible = rtcPresent;
  statusMenu[STATUS_SET_TIME].selectable = rtcPresent;
  statusMenu[STATUS_SET_TIME].enabled = rtcPresent;
  statusMenu[STATUS_NO_RTC].visible = !rtcPresent;

  const bool arcade = flashData.sys.deviceType == DEVICE_HKT_7300;
  const bool twin = flashData.sys.deviceType == DEVICE_HKT_7500;
  const bool panther = flashData.sys.deviceType == DEVICE_PANTHER_DC;
  const bool standard = flashData.sys.deviceType == DEVICE_HKT_7700;
  const bool arcadeAnalog = arcade && controllerType[TYPE_ARCADE_ANALOG].on;
  const bool twinAnalog = twin && controllerType[TYPE_TWIN_ANALOG].on;

  Menu *configs[] = {stickConfig, stick2Config, triggerConfig};
  Menu *deadzones[] = {stickDeadzones, stick2Deadzones, triggerDeadzones};
  const AxisSettings *axes[] = {&flashData.analog.x, &flashData.analog.x2, &flashData.analog.l};

  const char *sensitivities[] = {"Linear", "Aggressive", "Relaxed"};
  const char *gates[] = {"None", "Circle", "Square"};

  for (int i = 0; i < 3; i++) {
    Menu *config = configs[i];
    const AxisSettings *axis = axes[i];
    const bool forced = (i == 0 && arcadeAnalog) || (i < 2 && twinAnalog);
    const bool digital = config[CONFIG_MODE].on || forced;

    config[CONFIG_MODE].enabled = !forced;
    config[CONFIG_MODE].selectable = config[CONFIG_MODE].enabled;
    config[CONFIG_THRESHOLD].visible = digital;
    config[CONFIG_THRESHOLD].selectable = config[CONFIG_THRESHOLD].visible;
    config[CONFIG_SENSITIVITY].visible = true;
    config[CONFIG_SENSITIVITY].selectable = config[CONFIG_SENSITIVITY].visible;
    config[CONFIG_SENSITIVITY_VALUE].visible = true;
    config[CONFIG_GATE].visible = i < 2;
    config[CONFIG_GATE].selectable = config[CONFIG_GATE].visible;
    // gate mode only changes a square gate; a circle reads the same scaled or clamped
    config[CONFIG_GATE_MODE].visible = i < 2 && axis->gate == AXIS_GATE_SQUARE;
    config[CONFIG_GATE_MODE].selectable = config[CONFIG_GATE_MODE].visible;

    strcpy(config[CONFIG_MODE_VALUE].name, digital ? " < Digital >" : " < Analog >");
    snprintf(config[CONFIG_SENSITIVITY_VALUE].name, sizeof(config[CONFIG_SENSITIVITY_VALUE].name), " < %s >", sensitivities[axis->sensitivity]);
    snprintf(config[CONFIG_GATE].name, sizeof(config[CONFIG_GATE].name), "Gate: %s", gates[axis->gate]);
    strcpy(config[CONFIG_GATE_MODE].name, axis->gateMode == AXIS_GATE_SCALE ? "Gate Mode: Scale" : "Gate Mode: Clamp");

    if (i < 2) {
      strcpy(deadzones[i][DEADZONE_SHAPE_VALUE].name, axis->deadzoneShape == AXIS_AXIAL ? " < Axial >" : " < Radial >");
    }

    strcpy(deadzones[i][i == 2 ? TRIGGER_MODE_VALUE : DEADZONE_MODE_VALUE].name, axis->deadzoneMode == AXIS_SNAP ? " < Snap >" : " < Scale >");
  }

  // pantherDcPersonality always has Stick 2; keep the hidden toggles as the saved HKT-7700 choices
  calibrationMenu[CAL_STICK1].visible = standard || panther || arcadeAnalog || twinAnalog;
  calibrationMenu[CAL_STICK2].visible = (standard && controllerType[TYPE_STICK2].on) || panther || twinAnalog;
  calibrationMenu[CAL_TRIGGERS].visible = standard || panther;

  for (int row = CAL_STICK1; row <= CAL_TRIGGERS; row++) {
    calibrationMenu[row].selectable = calibrationMenu[row].visible;
  }

  mainMenu[2].visible = calibrationMenu[CAL_STICK1].visible;
  mainMenu[2].selectable = mainMenu[2].visible;

  controllerType[TYPE_ARCADE_ANALOG].visible = arcade;
  controllerType[TYPE_ARCADE_ANALOG].selectable = controllerType[TYPE_ARCADE_ANALOG].visible;
  controllerType[TYPE_ARCADE_PRIORITY].visible = arcadeAnalog;
  controllerType[TYPE_ARCADE_PRIORITY].selectable = controllerType[TYPE_ARCADE_PRIORITY].visible;
  controllerType[TYPE_ARCADE_PRIORITY_VALUE].visible = arcadeAnalog;

  controllerType[TYPE_TWIN_ANALOG].visible = twin;
  controllerType[TYPE_TWIN_ANALOG].selectable = controllerType[TYPE_TWIN_ANALOG].visible;
  controllerType[TYPE_TWIN_PRIORITY].visible = twinAnalog;
  controllerType[TYPE_TWIN_PRIORITY].selectable = controllerType[TYPE_TWIN_PRIORITY].visible;
  controllerType[TYPE_TWIN_PRIORITY_VALUE].visible = twinAnalog;

  const char *priorities[] = {" < Stick >", " < D-pad >", " < Combine >"};
  strcpy(controllerType[TYPE_ARCADE_PRIORITY_VALUE].name, priorities[flashData.sys.arcadePriority]);
  strcpy(controllerType[TYPE_TWIN_PRIORITY_VALUE].name, priorities[flashData.sys.twinPriority]);

  controllerType[TYPE_STICK2].visible = flashData.sys.deviceType == DEVICE_HKT_7700;
  controllerType[TYPE_STICK2_REPORT].visible = controllerType[TYPE_STICK2].visible && controllerType[TYPE_STICK2].on;
  controllerType[TYPE_STICK2_REPORT].selectable = controllerType[TYPE_STICK2_REPORT].visible;

#if PICO_RP2040 || PICO_RP2350A
  calibrationMenu[CAL_STICK2].visible = false;
  controllerType[TYPE_STICK2].visible = false;
  controllerType[TYPE_STICK2_REPORT].visible = false;
  controllerType[TYPE_STICK2_REPORT].selectable = controllerType[TYPE_STICK2_REPORT].visible;
  controllerType[TYPE_TWIN_ANALOG].visible = false;
  controllerType[TYPE_TWIN_ANALOG].selectable = controllerType[TYPE_TWIN_ANALOG].visible;
  controllerType[TYPE_TWIN_PRIORITY].visible = false;
  controllerType[TYPE_TWIN_PRIORITY].selectable = controllerType[TYPE_TWIN_PRIORITY].visible;
  controllerType[TYPE_TWIN_PRIORITY_VALUE].visible = false;
#endif

  settings[SETTING_PAGE_SWAP].visible = slot1Options[PERIPHERAL_VMU].selected || slot2Options[PERIPHERAL_VMU].selected;
  settings[SETTING_PAGE_SWAP].selectable = settings[SETTING_PAGE_SWAP].visible;

  pageSwapMenu[PAGE_COMBO].visible = pageSwapMenu[PAGE_COMBO_ENABLE].on;
  pageSwapMenu[PAGE_COMBO].selectable = pageSwapMenu[PAGE_COMBO].visible;
  pageSwapMenu[PAGE_COMBO_VALUE].visible = pageSwapMenu[PAGE_COMBO].visible;

  inGameMenu[IN_GAME_COMBO].visible = inGameMenu[IN_GAME_ENABLE].on;
  inGameMenu[IN_GAME_COMBO].selectable = inGameMenu[IN_GAME_ENABLE].on;
  inGameMenu[IN_GAME_COMBO_VALUE].visible = inGameMenu[IN_GAME_ENABLE].on;
  inGameMenu[IN_GAME_HOLD].visible = inGameMenu[IN_GAME_ENABLE].on;
  inGameMenu[IN_GAME_HOLD].selectable = inGameMenu[IN_GAME_ENABLE].on;
  inGameMenu[IN_GAME_HOLD_VALUE].visible = inGameMenu[IN_GAME_ENABLE].on;

  autoResetMenu[AUTO_RESET_TIMEOUT].visible = autoResetMenu[AUTO_RESET_ENABLE].on;
  autoResetMenu[AUTO_RESET_TIMEOUT].selectable = autoResetMenu[AUTO_RESET_ENABLE].on;
  autoResetMenu[AUTO_RESET_TIMEOUT_VALUE].visible = autoResetMenu[AUTO_RESET_ENABLE].on;

  turboMenu[TURBO_RATE].visible = turboMenu[TURBO_ENABLE].on;
  turboMenu[TURBO_RATE].selectable = turboMenu[TURBO_RATE].visible;
  turboMenu[TURBO_RATE_VALUE].visible = turboMenu[TURBO_ENABLE].on;
  const bool allowSocd = flashData.sys.deviceType != DEVICE_POPN_MUSIC;
  settings[SETTING_SOCD].visible = allowSocd;
  settings[SETTING_SOCD].selectable = settings[SETTING_SOCD].visible;
  socdMenu[SOCD_ENABLE].visible = allowSocd;
  socdMenu[SOCD_ENABLE].selectable = socdMenu[SOCD_ENABLE].visible;
  socdMenu[SOCD_MODE].visible = allowSocd && socdMenu[SOCD_ENABLE].on;
  socdMenu[SOCD_MODE].selectable = socdMenu[SOCD_MODE].visible;
  socdMenu[SOCD_MODE_VALUE].visible = socdMenu[SOCD_MODE].visible;

  calibrationMenu[CAL_STICK2].selectable = calibrationMenu[CAL_STICK2].visible;
  controllerType[TYPE_STICK2].selectable = controllerType[TYPE_STICK2].visible;

  switch (flashData.sys.deviceType) {
  case DEVICE_HKT_7700:
    strcpy(controllerType[TYPE_VALUE].name, " < HKT-7700 >");
    break;

  case DEVICE_HKT_7300:
    strcpy(controllerType[TYPE_VALUE].name, " < HKT-7300 >");
    break;

  case DEVICE_PANTHER_DC:
    strcpy(controllerType[TYPE_VALUE].name, " < PantherDC >");
    break;

  case DEVICE_HKT_7500:
    strcpy(controllerType[TYPE_VALUE].name, " < HKT-7500 >");
    break;

  case DEVICE_POPN_MUSIC:
    strcpy(controllerType[TYPE_VALUE].name, " < Pop'n Music >");
    break;
  }

  strcpy(oledMenu[OLED_MENU_TYPE].name,
         flashData.sys.oledType ? "OLED:     SSD1331" : "OLED:      SSD1306");

  oledMenu[OLED_MENU_VMU_NUMBER].visible = !flashData.sys.oledType;
  oledMenu[OLED_MENU_VMU_NUMBER].selectable = !flashData.sys.oledType;
  oledMenu[OLED_MENU_VMU_NUMBER_VALUE].visible = !flashData.sys.oledType;

  switch (flashData.vmu.showNumber) {
  case VMU_NUMBER_ON_CHANGE:
    strcpy(oledMenu[OLED_MENU_VMU_NUMBER_VALUE].name, " < On Change >");
    break;

  case VMU_NUMBER_NEVER:
    strcpy(oledMenu[OLED_MENU_VMU_NUMBER_VALUE].name, " < Never >");
    break;

  default:
    strcpy(oledMenu[OLED_MENU_VMU_NUMBER_VALUE].name, " < Always >");
    break;
  }

  switch (flashData.sys.menuCombo) {
  case MENU_COMBO_X_Y_START:
    strcpy(inGameMenu[IN_GAME_COMBO_VALUE].name, " < X+Y+Start >");
    break;

  case MENU_COMBO_A_B_X_Y:
    strcpy(inGameMenu[IN_GAME_COMBO_VALUE].name, " < A+B+X+Y >");
    break;

  case MENU_COMBO_DOWN_A_X:
    strcpy(inGameMenu[IN_GAME_COMBO_VALUE].name, " < Down+A+X >");
    break;
  }

  switch (flashData.sys.pageButtonCombo) {
  case PAGE_COMBO_START_LR:
    strcpy(pageSwapMenu[PAGE_COMBO_VALUE].name, " < Start + L/R >");
    break;

  case PAGE_COMBO_START_UD:
    strcpy(pageSwapMenu[PAGE_COMBO_VALUE].name, " < Start + U/D >");
    break;

  case PAGE_COMBO_A_X_LR:
    strcpy(pageSwapMenu[PAGE_COMBO_VALUE].name, " < A+X+L/R >");
    break;

  case PAGE_COMBO_ABXY_LR:
    strcpy(pageSwapMenu[PAGE_COMBO_VALUE].name, " < ABXY + L/R >");
    break;
  }

  sprintf(inGameMenu[IN_GAME_HOLD_VALUE].name, " < %ums >", flashData.sys.menuComboTimer250ms * 250u);
  sprintf(autoResetMenu[AUTO_RESET_TIMEOUT_VALUE].name, " < %us >", flashData.sys.autoResetTimer2s * 2u);
  sprintf(turboMenu[TURBO_RATE_VALUE].name, " < %uHz >", flashData.sys.turboRate);
  sprintf(micMenu[MIC_GAIN_VALUE].name, " < %u >", flashData.sys.micGain);
  const char *socdModes[SOCD_COUNT] = {[SOCD_OFF] = "Off", [SOCD_NEUTRAL] = "Neutral", [SOCD_NEUTRAL_UP] = "Neutral/Up", [SOCD_LAST_WIN] = "Last Win", [SOCD_FIRST_WIN] = "First Win"};
  snprintf(socdMenu[SOCD_MODE_VALUE].name, sizeof(socdMenu[SOCD_MODE_VALUE].name), " < %s >", socdModes[flashData.sys.socdMode]);

  for (int i = 0; i < PERIPHERAL_COUNT; i++) {
    slot1Options[i].selectable = i == PERIPHERAL_NONE || !slot2Options[i].selected;
    slot2Options[i].selectable = i == PERIPHERAL_NONE || !slot1Options[i].selected;

    if (slot1Options[i].selected) {
      strcpy(peripheralMenu[PERIPH_VALUE1].name, slot1Options[i].name);
    }

    if (slot2Options[i].selected) {
      strcpy(peripheralMenu[PERIPH_VALUE2].name, slot2Options[i].name);
    }
  }

  peripheralMenu[PERIPH_PALETTE1].visible = DISPLAY_COLOR && slot1Options[PERIPHERAL_VMU].selected;
  peripheralMenu[PERIPH_PALETTE2].visible = DISPLAY_COLOR && slot2Options[PERIPHERAL_VMU].selected;
  peripheralMenu[PERIPH_PALETTE1].selectable = peripheralMenu[PERIPH_PALETTE1].visible;
  peripheralMenu[PERIPH_PALETTE2].selectable = peripheralMenu[PERIPH_PALETTE2].visible;

  peripheralMenu[PERIPH_BEEP1].visible = slot1Options[PERIPHERAL_VMU].selected;
  peripheralMenu[PERIPH_BEEP2].visible = slot2Options[PERIPHERAL_VMU].selected;
  peripheralMenu[PERIPH_BEEP1].selectable = peripheralMenu[PERIPH_BEEP1].visible;
  peripheralMenu[PERIPH_BEEP2].selectable = peripheralMenu[PERIPH_BEEP2].visible;

  beepMenu[BEEP_STARTUP].visible = beepMenu[BEEP_ENABLE].on;
  beepMenu[BEEP_STARTUP].selectable = beepMenu[BEEP_ENABLE].on;
  beepMenu[BEEP_STARTUP].enabled = beepMenu[BEEP_ENABLE].on;
  beepMenu[BEEP_MODE].visible = beepMenu[BEEP_ENABLE].on && beepMenu[BEEP_STARTUP].on;
  beepMenu[BEEP_MODE].selectable = beepMenu[BEEP_MODE].visible;
  beepMenu[BEEP_MODE_VALUE].visible = beepMenu[BEEP_MODE].visible;
  strcpy(beepMenu[BEEP_MODE_VALUE].name, flashData.sys.startupBeepMode == STARTUP_BEEP_RANDOM ? " < Random >" : " < Always >");

  peripheralMenu[PERIPH_MIC1].visible = slot1Options[PERIPHERAL_MICROPHONE].selected;
  peripheralMenu[PERIPH_MIC2].visible = slot2Options[PERIPHERAL_MICROPHONE].selected;
  peripheralMenu[PERIPH_MIC1].selectable = peripheralMenu[PERIPH_MIC1].visible;
  peripheralMenu[PERIPH_MIC2].selectable = peripheralMenu[PERIPH_MIC2].visible;
}

static int openMainMenu(Menu *self)
{
  // Back is the last row; select this submenu's first usable row before leaving
  if (self == &currentMenu[currentNumEntries - 1]) {
    self->selected = false;

    for (int i = 0; i < currentNumEntries; i++) {
      if (currentMenu[i].visible && currentMenu[i].selectable) {
        currentMenu[i].selected = true;
        break;
      }
    }
  }

  currentMenu = mainMenu;
  currentNumEntries = sizeof(mainMenu) / sizeof(Menu);
  menuScrollOffset = 0;
  return (1);
}

static int openSettingsMenu(Menu *self)
{
  if (self == &currentMenu[currentNumEntries - 1]) {
    self->selected = false;

    for (int i = 0; i < currentNumEntries; i++) {
      if (currentMenu[i].visible && currentMenu[i].selectable) {
        currentMenu[i].selected = true;
        break;
      }
    }
  }

  currentMenu = settings;
  currentNumEntries = SETTING_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int openCalibrationMenu(Menu *self)
{
  if (self == &currentMenu[currentNumEntries - 1]) {
    self->selected = false;

    for (int i = 0; i < currentNumEntries; i++) {
      if (currentMenu[i].visible && currentMenu[i].selectable) {
        currentMenu[i].selected = true;
        break;
      }
    }
  }

  currentMenu = calibrationMenu;
  currentNumEntries = sizeof(calibrationMenu) / sizeof(Menu);
  menuScrollOffset = 0;
  return (1);
}

static int openStickMenu(Menu *self)
{
  calibrateStick2 = self == &calibrationMenu[CAL_STICK2];
  currentMenu = calibrateStick2 ? stick2Config : stickConfig;
  currentNumEntries = CONFIG_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int openTriggerMenu(Menu *self)
{
  currentMenu = triggerConfig;
  currentNumEntries = CONFIG_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int openPeripheralMenu(Menu *self)
{
  if (currentMenu == beepMenu) {
    beepMenu[BEEP_BACK].selected = false;
    beepMenu[BEEP_ENABLE].selected = true;
  }

  if (currentMenu == micMenu) {
    micMenu[MIC_BACK].selected = false;
    micMenu[MIC_GAIN].selected = true;
  }

  currentMenu = peripheralMenu;
  currentNumEntries = PERIPH_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int openDeviceIdentityMenu(Menu *self)
{
  currentMenu = controllerType;
  currentNumEntries = TYPE_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int cycleControllerIdentity(Menu *self)
{
  const int direction = !gpio_get(BOARD_BUTTON_LEFT) ? -1 : 1;
  flashData.sys.deviceType = (flashData.sys.deviceType + direction + DEVICE_COUNT) % DEVICE_COUNT;
#if PICO_RP2040 || PICO_RP2350A
  if (flashData.sys.deviceType == DEVICE_PANTHER_DC) {
    flashData.sys.deviceType = (flashData.sys.deviceType + direction + DEVICE_COUNT) % DEVICE_COUNT;
  }
#endif

  settingsRestrictBoardOptions();
  controllerConfigureAxes();
  controllerClampSavedThresholds();
  controllerSetupInputs();

  return 1;
}

static int toggleOption(Menu *self)
{
  // identity overrides leave the saved normal stick modes alone
  const bool arcade = flashData.sys.deviceType == DEVICE_HKT_7300 && flashData.sys.arcadeAnalog;
  const bool twin = flashData.sys.deviceType == DEVICE_HKT_7500 && flashData.sys.twinAnalog;

  if ((self == &stickConfig[CONFIG_MODE] && (arcade || twin)) || (self == &stick2Config[CONFIG_MODE] && twin)) {
    return 1;
  }

  if (self == &controllerType[TYPE_STICK2]) {
    self->on = !self->on;

    if (!self->on) {
      controllerType[TYPE_STICK2_REPORT].on = false;
    }

    flashData.sys.stick2Enable = self->on ? 0x01u : 0x00u;
  } else if (self == &controllerType[TYPE_STICK2_REPORT]) {
    self->on = controllerType[TYPE_STICK2].on && !self->on;
    flashData.sys.stick2Enable = controllerType[TYPE_STICK2].on ? 0x01u : 0x00u;

    if (self->on) {
      flashData.sys.stick2Enable |= 0x10u;
    }
  } else if (self->type == TOGGLE || self == &stickConfig[CONFIG_MODE] || self == &stick2Config[CONFIG_MODE] || self == &triggerConfig[CONFIG_MODE]) {
    self->on = !self->on;
    copyMenuSettingsToRam();

    if (self == &controllerType[TYPE_ARCADE_ANALOG] || self == &controllerType[TYPE_TWIN_ANALOG]) {
      controllerSetupInputs();
    }
  }

  controllerConfigureAxes();
  controllerClampSavedThresholds();
  return 1;
}

static int toggleOledFlip(Menu *self)
{
  // keep the existing DMA-safe OLED reinitialization and lockout
  if ((to_ms_since_boot(get_absolute_time()) - flipLockout) > 100) {
    self->on = !self->on;
    flipLockout = to_ms_since_boot(get_absolute_time());
    cancel_repeating_timer(&redrawTimer);
    copyMenuSettingsToRam();

    settingsWriteFlash();

    if (flashData.sys.oledType) {
      ssd1331ResetPanel();
    } else {
      ssd1306Init();
    }

    sleep_ms(100);

    add_repeating_timer_ms(-10, redrawMenuTimerCallback, NULL, &redrawTimer);
  }

  return 1;
}

static void refreshPaletteEntries(void)
{
  const VmuPalette *palette = &flashData.vmu.vmu[palettePage - 1];
  const bool lcd = paletteType == PALETTE_LCD;
  snprintf(paletteEntries[0].name, sizeof(paletteEntries[0].name), "VMU %u", palettePage);
  switch (paletteType) {
  case PALETTE_COLOR:
    strcpy(paletteEntries[1].name, "color");
    break;
  case PALETTE_GRADIENT:
    strcpy(paletteEntries[1].name, "gradient");
    break;
  default:
    strcpy(paletteEntries[1].name, "animated");
    break;
  }
  paletteEntries[2].visible = paletteType == PALETTE_ANIMATED;
  paletteEntries[2].selectable = paletteEntries[2].visible;
  paletteEntries[3].visible = paletteType == PALETTE_ANIMATED && palette->animType != ANIM_RAINBOW;
  paletteEntries[3].selectable = paletteEntries[3].visible;

  if (lcd) {
    strcpy(paletteEntries[1].name, "lcd");
    strcpy(paletteEntries[2].name, "invert");
    strcpy(paletteEntries[3].name, palette->lcdInvert ? "yes" : "no");
    paletteEntries[2].visible = true;
    paletteEntries[2].selectable = false;
    paletteEntries[3].visible = true;
    paletteEntries[3].selectable = paletteEntries[3].visible;
  }

  if (paletteType == PALETTE_ANIMATED) {
    switch (palette->animType) {
    case ANIM_PLASMA:
      strcpy(paletteEntries[2].name, "plasma");
      break;
    case ANIM_RAINBOW:
      strcpy(paletteEntries[2].name, "rainbow");
      break;
    default:
      strcpy(paletteEntries[2].name, "gradient");
      break;
    }

    if (palette->animType == ANIM_GRADIENT) {
      const uint8_t direction = palette->gradAnimDir <= GRAD_SE ? palette->gradAnimDir : GRAD_E;
      strcpy(paletteEntries[3].name, paletteDirections[direction].name);
    } else if (palette->animType == ANIM_PLASMA) {
      const uint8_t type = palette->plasmaType <= PLASMA_RAINBOW ? palette->plasmaType : PLASMA_GRADIENT;
      strcpy(paletteEntries[3].name, plasmaTypes[type].name);
    }
  }
}

static void drawPaletteEditor(void)
{
  const uint64_t now = to_us_since_boot(get_absolute_time());
  const VmuPalette *palette = &flashData.vmu.vmu[palettePage - 1];
  const bool lcd = paletteType == PALETTE_LCD;
  displayClear();
  // fixed Arial anchors and arrow edges measured from the 96x64 mockups
  int textX[4] = {63, 85, 83, 69};
  int textY[4] = {50, 37, 25, 13};
  int leftEdge[4] = {28, 6, 8, 21};
  int rightEdge[4] = {palettePage == 1 ? 66 : 67, 56, 54, 42};
  int arrowY[4] = {55, 42, 30, 18};

  if (lcd) {
    textX[1] = 74;
    leftEdge[1] = 16;
    rightEdge[1] = 38;
    textX[2] = 81;
    textY[2] = 20;
    textX[3] = palette->lcdInvert ? 76 : 74;
    textY[3] = 8;
    leftEdge[3] = palette->lcdInvert ? 14 : 16;
    rightEdge[3] = palette->lcdInvert ? 40 : 38;
    arrowY[3] = 13;
  }

  if (paletteType == PALETTE_COLOR) {
    textX[1] = 77;
    leftEdge[1] = 13;
    rightEdge[1] = 45;
  } else if (paletteType == PALETTE_GRADIENT) {
    rightEdge[1] = 52;
  }

  if (paletteType == PALETTE_ANIMATED) {
    switch (palette->animType) {
    case ANIM_PLASMA:
      textX[2] = 80;
      leftEdge[2] = 11;
      rightEdge[2] = 51;
      break;

    case ANIM_RAINBOW:
      break;

    default:
      break;
    }

    if (palette->animType == ANIM_GRADIENT) {
      const uint8_t direction = palette->gradAnimDir <= GRAD_SE ? palette->gradAnimDir : GRAD_E;
      textX[3] = paletteDirections[direction].textX;
      leftEdge[3] = paletteDirections[direction].leftEdge;
      rightEdge[3] = paletteDirections[direction].rightEdge;
    } else if (palette->animType == ANIM_PLASMA) {
      const uint8_t type = palette->plasmaType <= PLASMA_RAINBOW ? palette->plasmaType : PLASMA_GRADIENT;
      textX[3] = plasmaTypes[type].textX;
      leftEdge[3] = plasmaTypes[type].leftEdge;
      rightEdge[3] = plasmaTypes[type].rightEdge;
    }
  }

  for (int entry = 0; entry < 4; entry++) {
    if (!paletteEntries[entry].visible) {
      continue;
    }

    displayPutString(paletteEntries[entry].name, textX[entry], textY[entry], 0xffff);

    if (!paletteGridActive && paletteEntries[entry].selected) {
      displayDrawArrow(95 - leftEdge[entry], arrowY[entry], +1, 0xffff);
      displayDrawArrow(95 - rightEdge[entry], arrowY[entry], -1, 0xffff);
    }
  }

  if (paletteType == PALETTE_COLOR || paletteType == PALETTE_GRADIENT) {
    // 5x5 swatches, eight pixels apart; keep the outline visible outside the grid too
    for (int swatch = 0; swatch < 24; swatch++) {
      const int x = 84 - (swatch % 6) * 8;
      const int y = 29 - (swatch / 6) * 8;
      const PaletteSwatch *colors = &paletteSwatches[paletteType][swatch];

      for (int row = 0; row < 5; row++) {
        for (int column = 0; column < 5; column++) {
          displaySetPixel(x + 4 - column, y + 4 - row, row + column <= 4 ? colors->color : colors->color2);
        }
      }

      if (swatch == paletteSelection[palettePage - 1][paletteType]) {
        displayDrawRect(x - 1, x + 5, y - 1, y + 5, 0xffff);
      }
    }
  }

  if (lcd) {
    // 36x36 background, four pixels from the bottom/right of the display
    for (int y = 4; y < 40; y++) {
      for (int x = 4; x < 40; x++) {
        displaySetPixel(x, y, 0x544e);
      }
    }

    // native axes are reversed: subtract one pixel to shift the shadow right and down
    for (int pass = 0; pass < 2; pass++) {
      const int offset = pass == 0 ? 1 : 0;
      const uint16_t ink = pass == 0 ? 0x43ad : 0x1a8a;

      for (int row = 0; row < 32; row++) {
        for (int column = 0; column < 32; column++) {
          const bool on = paletteIcon[row * 4 + column / 8] & (0x80u >> (column % 8));

          if (on != (palette->lcdInvert != 0)) {
            displaySetPixel(37 - column - offset, 37 - row - offset, ink);
          }
        }
      }
    }

    displayFlush();
    return;
  }

  int minX = 32, maxX = -1, minY = 32, maxY = -1;

  for (int row = 0; row < 32; row++) {
    for (int column = 0; column < 32; column++) {
      if (paletteIcon[row * 4 + column / 8] & (0x80u >> (column % 8))) {
        if (column < minX) {
          minX = column;
        }

        if (column > maxX) {
          maxX = column;
        }

        if (row < minY) {
          minY = row;
        }

        if (row > maxY) {
          maxY = row;
        }
      }
    }
  }

  // six-pixel bottom/right inset, using the same effects as the live scaled LCD
  for (int row = minY; row <= maxY; row++) {
    for (int column = minX; column <= maxX; column++) {
      if (paletteIcon[row * 4 + column / 8] & (0x80u >> (column % 8))) {
        const uint16_t ink = vmuPaletteColor(palette, column - minX, row - minY, maxX - minX + 1, maxY - minY + 1, now / 1000);
        displaySetPixel(37 - column, 37 - row, ink);
      }
    }
  }

  displayFlush();
}

static int editVmuPalette(Menu *self)
{
  if (!DISPLAY_COLOR) {
    return 1;
  }

  setMenuRedraw(false);
  palettePage = flashData.vmu.currentPage;

  if (palettePage < 1 || palettePage > 8) {
    palettePage = 1;
  }

  for (int entry = 0; entry < 4; entry++) {
    paletteEntries[entry].selected = entry == 0;
  }

  paletteGridActive = false;

  // solid and gradient selections now survive type changes and subsequent editor visits
  memset(paletteSelection, 0, sizeof(paletteSelection));

  for (int page = 0; page < 8; page++) {
    const VmuPalette *saved = &flashData.vmu.vmu[page];

    for (int swatch = 0; swatch < 24; swatch++) {
      if (saved->color.word == paletteSwatches[PALETTE_COLOR][swatch].color) {
        paletteSelection[page][PALETTE_COLOR] = swatch;
      }

      if (saved->gColor1.word == paletteSwatches[PALETTE_GRADIENT][swatch].color && saved->gColor2.word == paletteSwatches[PALETTE_GRADIENT][swatch].color2) {
        paletteSelection[page][PALETTE_GRADIENT] = swatch;
      }
    }
  }

  int selected = 0;
  bool loadPage = true, changed = true, waitRelease = true, exiting = false;
  bool firstFrame = true;

  while (true) {
    pollRtcAndRefreshMenuClock();

    if (loadPage) {
      paletteType = flashData.vmu.vmu[palettePage - 1].palette;

      if (paletteType == PALETTE_LCD_INVERT) {
        paletteType = PALETTE_LCD; // one UI option for both stored LCD types
      }

      if (paletteType > PALETTE_LCD) {
        paletteType = PALETTE_COLOR;
      }

      vmuReadMonoIcon(palettePage, paletteIcon);
      loadPage = false;
    }

    VmuPalette *saved = &flashData.vmu.vmu[palettePage - 1];
    saved->palette = paletteType;

    if (paletteType == PALETTE_LCD && saved->lcdInvert) {
      saved->palette = PALETTE_LCD_INVERT;
    }

    if (firstFrame) {
      paletteNextFrame = to_us_since_boot(get_absolute_time());
      paletteNextFrame = paletteNextFrame - paletteNextFrame % VMU_ANIMATION_FRAME_US + VMU_ANIMATION_FRAME_US;
      refreshPaletteEntries();
      drawPaletteEditor();
      firstFrame = false;
      changed = false;
    }

    const bool back = !gpio_get(BOARD_BUTTON_B);

    if (exiting && !back) {
      break;
    }

    const uint64_t now = to_us_since_boot(get_absolute_time());

    // keep previewing while idle or holding a key, but defer a B focus change until release
    if ((changed && !back) || (paletteType == PALETTE_ANIMATED && now >= paletteNextFrame)) {
      paletteNextFrame = to_us_since_boot(get_absolute_time());
      paletteNextFrame = paletteNextFrame - paletteNextFrame % VMU_ANIMATION_FRAME_US + VMU_ANIMATION_FRAME_US;
      refreshPaletteEntries();
      drawPaletteEditor();
      changed = false;
    }

    const bool enter = !gpio_get(BOARD_BUTTON_A);
    const bool up = !gpio_get(BOARD_BUTTON_UP);
    const bool down = !gpio_get(BOARD_BUTTON_DOWN);
    const bool left = !gpio_get(BOARD_BUTTON_LEFT);
    const bool right = !gpio_get(BOARD_BUTTON_RIGHT);
    const bool directionEdit = paletteGridActive && paletteType == PALETTE_GRADIENT &&
                               !gpio_get(BOARD_BUTTON_X);
    const bool pressed = back || enter || up || down || left || right;
    sleep_ms(1);

    if (exiting) {
      continue;
    }

    if (directionEdit && !back && !enter && (up != down || left != right)) {
      // examine both axes together, including a diagonal added while X stays held
      uint8_t direction = saved->gradDir;

      if (up != down && left != right) {
        if (up) {
          direction = left ? GRAD_NW : GRAD_NE;
        } else {
          direction = left ? GRAD_SW : GRAD_SE;
        }
      } else if (up != down) {
        direction = up ? GRAD_N : GRAD_S;
      } else if (left != right) {
        direction = left ? GRAD_W : GRAD_E;
      }

      if (direction != saved->gradDir) {
        saved->gradDir = direction;
        changed = true;
      }

      waitRelease = true;
      continue;
    }

    if (waitRelease) {
      if (!pressed) {
        waitRelease = false;
      }

      continue;
    }

    if (!pressed) {
      continue;
    }

    waitRelease = true;

    if (back) {
      if (paletteGridActive) {
        paletteGridActive = false;
      } else {
        exiting = true;
      }
    } else if (paletteGridActive) {
      if (directionEdit) {
        continue;
      }

      uint8_t *selection = &paletteSelection[palettePage - 1][paletteType];
      int row = *selection / 6;
      int column = *selection % 6;

      if (up) {
        row = (row + 3) % 4;
      } else if (down) {
        row = (row + 1) % 4;
      } else if (left) {
        column = (column + 5) % 6;
      } else if (right) {
        column = (column + 1) % 6;
      }

      *selection = row * 6 + column;
      const PaletteSwatch *preset = &paletteSwatches[paletteType][*selection];

      if (paletteType == PALETTE_COLOR) {
        saved->color.word = preset->color;
      } else {
        saved->gColor1.word = preset->color;
        saved->gColor2.word = preset->color2;
      }
    } else if (up || down) {
      paletteEntries[selected].selected = false;
      do {
        selected = (selected + 4 + (up ? -1 : 1)) % 4;
      } while (!paletteEntries[selected].visible || !paletteEntries[selected].selectable);
      paletteEntries[selected].selected = true;
    } else if (selected == 0 && (left || right)) {
      if (left) {
        palettePage--;
      } else {
        palettePage++;
      }

      if (palettePage == 0) {
        palettePage = 8;
      }

      if (palettePage == 9) {
        palettePage = 1;
      }

      loadPage = true;
    } else if (selected == 1) {
      if (enter && (paletteType == PALETTE_COLOR || paletteType == PALETTE_GRADIENT)) {
        paletteGridActive = true;
      } else if (left || right) {
        paletteType = (paletteType + 4 + (left ? -1 : 1)) % 4;
      }
    } else if (selected == 2 && (enter || left || right)) {
      saved->animType = (saved->animType + 3 + (left ? -1 : 1)) % 3;
    } else if (selected == 3 && (enter || left || right)) {
      if (paletteType == PALETTE_LCD) {
        saved->lcdInvert = !saved->lcdInvert;
      } else if (saved->animType == ANIM_GRADIENT) {
        saved->gradAnimDir = (saved->gradAnimDir + 8 + (left ? -1 : 1)) % 8;
      } else {
        saved->plasmaType = (saved->plasmaType + 5 + (left ? -1 : 1)) % 5;
      }
    }

    changed = true;
  }

  setMenuRedraw(true);
  return 1;
}

// like map(), but retain fractional travel and round the final pixel position
static int mapRounded(float value, float inputMin, float inputMax, int outputMin, int outputMax)
{
  if (value <= inputMin) {
    return outputMin;
  }

  if (value >= inputMax) {
    return outputMax;
  }

  return outputMin + lroundf((value - inputMin) * (outputMax - outputMin) / (inputMax - inputMin));
}

// pressed bits are Up, Down, Left, Right; coordinates use the native framebuffer axes
static void drawButtonTestDpad(int x, int y, uint8_t pressed, bool round, uint16_t activeColor)
{
  if (round) {
    // midpoint-circle outline measured from the 27x27 mockup, from center to top
    const int halfWidth[14] = {13, 13, 13, 13, 12, 12, 11, 11, 10, 9, 8, 7, 5, 3};

    for (int row = -13; row <= 13; row++) {
      for (int column = -halfWidth[abs(row)]; column <= halfWidth[abs(row)]; column++) {
        const int dx = abs(column), dy = abs(row);
        uint16_t ink = DISPLAY_COLOR ? 0x4a49 : 0; // mockup dark grey
        if ((row > dx && (pressed & 1u)) || (-row > dx && (pressed & 2u)) || (column > dy && (pressed & 4u)) || (-column > dy && (pressed & 8u))) {
          ink = activeColor;
        }

        if (dx == dy || dx == halfWidth[dy] || dy == 13 || dx > halfWidth[dy + 1]) {
          ink = 0xffff; // fixed white circumference and quadrant dividers
        }

        displaySetPixel(x + column, y + row, ink);
      }
    }

    return;
  }

  // the 25x25 cross has nine-pixel arms and one-pixel rounded tips
  for (int row = -12; row <= 12; row++) {
    for (int column = -12; column <= 12; column++) {
      const int dx = abs(column), dy = abs(row);

      if ((dx > 4 && dy > 4) || dx + dy > 15) {
        continue;
      }

      uint16_t ink = DISPLAY_COLOR ? 0xc618 : 0; // light grey on color, hollow on mono
      if ((row >= dx && (pressed & 1u)) || (-row >= dx && (pressed & 2u)) || (column >= dy && (pressed & 4u)) || (-column >= dy && (pressed & 8u))) {
        ink = 0x5acb; // each pressed arm tapers inward to the center pixel
      }

      if (!DISPLAY_COLOR && (dx == 12 || dy == 12 || dx + dy == 15 || (dx == 4 && dy > 4) || (dy == 4 && dx > 4))) {
        ink = 0xffff; // keep the cross outline visible when all directions are released
      }

      displaySetPixel(x + column, y + row, ink);
    }
  }
}

static void readButtonTestInputs(ButtonTestInputs *inputs)
{
  const bool panther = flashData.sys.deviceType == DEVICE_PANTHER_DC;
  const bool standard = flashData.sys.deviceType == DEVICE_HKT_7700;
  const bool arcade = flashData.sys.deviceType == DEVICE_HKT_7300 && flashData.sys.arcadeAnalog;
  const bool twin = flashData.sys.deviceType == DEVICE_HKT_7500 && flashData.sys.twinAnalog;
  const bool secondStick = panther || (standard && (flashData.sys.stick2Enable & 1u)) || twin;
  const AxisSettings *axes[2][2] = {{&flashData.analog.x, &flashData.analog.y}, {&flashData.analog.x2, &flashData.analog.y2}};

  memset(inputs, 0, sizeof(*inputs));
  for (int button = 0; button < NUM_BUTTONS; button++) {
    const int pin = buttonInfos[button].pin;
    inputs->pressed[button] = pin >= 0 && !gpio_get(pin);
  }

  if (standard || panther || arcade || twin) {
    for (int stick = 0; stick < (secondStick ? 2 : 1); stick++) {
      if ((arcade || twin) && (!axes[stick][0]->calibrated || !axes[stick][1]->calibrated)) {
        continue;
      }

      adc_select_input(controllerStickInputs[stick][0]);
      inputs->raw[stick * 2] = adc_read();
      adc_select_input(controllerStickInputs[stick][1]);
      inputs->raw[stick * 2 + 1] = adc_read();
    }
  }

  if (standard || panther) {
    adc_select_input(BOARD_ADC_TRIGGER_L_INPUT);
    inputs->raw[4] = adc_read();
    adc_select_input(BOARD_ADC_TRIGGER_R_INPUT);
    inputs->raw[5] = adc_read();
  }
}

static void drawButtonTest(const ButtonTestInputs *inputs)
{
  displayClear();
  const bool panther = flashData.sys.deviceType == DEVICE_PANTHER_DC;
  const bool arcade = flashData.sys.deviceType == DEVICE_HKT_7300;
  const bool twin = flashData.sys.deviceType == DEVICE_HKT_7500;
  const bool popn = flashData.sys.deviceType == DEVICE_POPN_MUSIC;

  if (flashData.sys.deviceType != DEVICE_HKT_7700 && !panther && !arcade && !twin && !popn) {
    displayFlush();
    return;
  }

  const bool secondStick = panther || (flashData.sys.stick2Enable & 0x01u);
  const uint16_t red = paletteSwatches[0][0].color;
  const uint16_t green = paletteSwatches[0][7].color;
  const uint16_t blue = paletteSwatches[0][11].color; // azure
  const uint16_t white = paletteSwatches[0][23].color;
  const uint16_t gray = 0x94b2;       // mockup box outline grey
  const uint16_t background = 0x4208; // approximately #3f3f3f in RGB565
  const int offset = MENU_X_OFFSET;

  if (popn) {
    // left to right: La, Ua, Da, Ra, A, X, B, Y, C, then Start
    const int buttons[10] = {6, 4, 5, 7, 0, 2, 1, 3, 9, 8};
    const int centerX[9] = {12, 21, 30, 39, 48, 57, 66, 75, 84};
    const int centerY[9] = {43, 26, 43, 26, 43, 26, 43, 26, 43};
    const uint16_t yellow = paletteSwatches[0][3].color;
    const uint16_t colors[10] = {white, yellow, green, blue, red, blue, green, yellow, white, white};

    for (int button = 0; button < 10; button++) {
      if (!DISPLAY_COLOR && button < 9) {
        displayDrawCircle(95 - centerX[button] + offset, 63 - centerY[button], 7, white);
      }

      uint16_t ink = colors[button];

      if (!inputs->pressed[buttons[button]]) {
        if (!DISPLAY_COLOR) {
          continue;
        }

        // same one-quarter brightness as the other color button-test layouts
        const uint16_t dimRed = ((ink >> 11) & 31u) / 4u;
        const uint16_t dimGreen = ((ink >> 5) & 63u) / 4u;
        const uint16_t dimBlue = (ink & 31u) / 4u;
        ink = (dimRed << 11) | (dimGreen << 5) | dimBlue;
      }

      if (button == 9) {
        displayPutString("S", 49 + offset, 45, ink);
      } else {
        displayFillCircle(95 - centerX[button] + offset, 63 - centerY[button], 7, ink);
      }
    }

    displayFlush();
    return;
  }

  uint8_t directions = 0;

  for (int direction = 0; direction < 4; direction++) {
    if (inputs->pressed[4 + direction]) {
      directions |= 1u << direction;
    }
  }

  uint8_t directions2 = 0;

  if (panther || twin) {
    for (int direction = 0; direction < 4; direction++) {
      if (inputs->pressed[12 + direction]) {
        directions2 |= 1u << direction;
      }
    }
  }

  if (arcade || twin) {
    if (arcade ? flashData.sys.arcadeAnalog : flashData.sys.twinAnalog) {
      const AxisSettings *axes[2][2] = {{&flashData.analog.x, &flashData.analog.y},
                                        {&flashData.analog.x2, &flashData.analog.y2}};

      for (int stick = 0; stick < (twin ? 2 : 1); stick++) {
        if (!axes[stick][0]->calibrated || !axes[stick][1]->calibrated) {
          continue;
        }

        const uint16_t rawX = inputs->raw[stick * 2];
        const uint16_t rawY = inputs->raw[stick * 2 + 1];
        uint8_t x, y;
        controllerScaleStick(rawX, rawY, stick, &x, &y, false);
        const uint8_t priority = arcade ? flashData.sys.arcadePriority : flashData.sys.twinPriority;

        if (stick == 0) {
          directions = controllerMergeDpad(directions, x, y, priority);
        } else {
          directions2 = controllerMergeDpad(directions2, x, y, priority);
        }
      }
    }

    const uint16_t activeColor = paletteSwatches[0][twin ? 2 : 7].color; // goldenrod / green
    drawButtonTestDpad(73 + offset, twin ? 32 : 33, directions, true, activeColor);

    if (twin) {
      drawButtonTestDpad(22 + offset, 32, directions2, true, activeColor);
    }

    // A, B, X, Y, Start, C, Z, D; ink top-left coordinates from the mockups
    const int buttons[8] = {0, 1, 2, 3, 8, 9, 10, 11};
    char *labels[8] = {"A", "B", "X", "Y", "S", "C", "Z", "D"};
    const int buttonX[2][8] = {{62, 72, 54, 64, 44, 82, 75, 0},
                               {70, 71, 20, 19, 45, 0, 0, 45}};
    const int buttonY[2][8] = {{35, 30, 24, 19, 44, 24, 13, 0},
                               {48, 7, 48, 7, 39, 0, 0, 17}};

    for (int button = 0; button < 8; button++) {
      if ((twin && (button == 5 || button == 6)) || (arcade && button == 7)) {
        continue;
      }

      uint16_t ink = activeColor;

      if (button == 4) {
        ink = twin ? white : paletteSwatches[0][3].color; // Start is yellow on the arcade stick
      }

      if (button == 7) {
        ink = white;
      }

      if (!inputs->pressed[buttons[button]]) {
        if (!DISPLAY_COLOR) {
          continue;
        }

        // released glyphs keep their hue at one-quarter brightness
        const uint16_t dimRed = ((ink >> 11) & 31u) / 4u;
        const uint16_t dimGreen = ((ink >> 5) & 63u) / 4u;
        const uint16_t dimBlue = (ink & 31u) / 4u;
        ink = (dimRed << 11) | (dimGreen << 5) | dimBlue;
      }

      displayPutString(labels[button], 95 - buttonX[twin][button] + offset, 54 - buttonY[twin][button], ink);
    }

    displayFlush();
    return;
  }

  int dpadX = 64;
  if (panther) {
    dpadX = 67;
  } else if (secondStick) {
    dpadX = 65;
  }
  const int dpadY = secondStick ? 15 : 16;

  if (panther && inputs->pressed[2]) {
    directions = directions2;
    displayPutString("2", 77 + offset, 0, white);
  }

  drawButtonTestDpad(dpadX + offset, dpadY, directions, false, 0);

  // map complete pairs with the same scaling and zones as Maple
  const uint16_t *raw = inputs->raw;
  uint8_t output[6] = {128, 128, 128, 128, 0, 0};
  uint16_t ink[6] = {green, green, green, green, green, green};

  for (int stick = 0; stick < (secondStick ? 2 : 1); stick++) {
    const int axis = stick * 2;
    controllerScaleStick(raw[axis], raw[axis + 1], stick, &output[axis], &output[axis + 1], false);
    const enum ControllerZone zone = controllerStickZone(raw[axis], raw[axis + 1], stick);
    ink[axis] = white;
    if (zone == CONTROLLER_ZONE_INNER) {
      ink[axis] = green;
    } else if (zone == CONTROLLER_ZONE_OUTER) {
      ink[axis] = blue;
    }
    ink[axis + 1] = ink[axis];
  }

  for (int trigger = 0; trigger < 2; trigger++) {
    const int axis = trigger + 4;
    output[axis] = controllerScaleTrigger(raw[axis], trigger, false);
    const enum ControllerZone zone = controllerTriggerZone(raw[axis], trigger);
    ink[axis] = white;
    if (zone == CONTROLLER_ZONE_INNER) {
      ink[axis] = green;
    } else if (zone == CONTROLLER_ZONE_OUTER) {
      ink[axis] = blue;
    }
  }

  // stick swapping is already done by the paired mapper
  if (flashData.analog.swapLR) {
    const uint8_t value = output[4];
    output[4] = output[5];
    output[5] = value;
    const uint16_t color = ink[4];
    ink[4] = ink[5];
    ink[5] = color;
  }

  // 24x24 stick boxes; a 2x2 dot travels eleven pixels either side of center
  const int boxX[2] = {58, 14};
  const int boxY[2] = {37, 0};

  for (int stick = 0; stick < (secondStick ? 2 : 1); stick++) {
    const int axis = stick * 2;

    if (DISPLAY_COLOR) {
      displayFillRect(boxX[stick] + offset, boxX[stick] + 23 + offset, boxY[stick], boxY[stick] + 23, background);
    }

    displayDrawRect(boxX[stick] + offset, boxX[stick] + 23 + offset, boxY[stick], boxY[stick] + 23, gray);
    const int dotX = boxX[stick] + mapRounded(output[axis], 0, 255, 22, 0) + offset;
    const int dotY = boxY[stick] + mapRounded(output[axis + 1], 0, 255, 22, 0);
    uint16_t dotColor = white;

    if (ink[axis] == green && ink[axis + 1] == green) {
      dotColor = green;
    } else if (ink[axis] == blue || ink[axis + 1] == blue) {
      dotColor = blue;
    }

    displayFillRect(dotX, dotX + 1, dotY, dotY + 1, dotColor);
  }

  displayPutHexByte(56 + offset, 56, output[0], ink[0]);
  displayPutHexByte(81 + offset, 31, output[1], ink[1]);

  if (secondStick) {
    displayPutHexByte(47 + offset, 0, output[2], ink[2]);
    displayPutHexByte(22 + offset, 25, output[3], ink[3]);
  }

  // trigger outlines are 9x58, leaving a seven-pixel-wide, 56-pixel-tall fill
  for (int trigger = 0; trigger < 2; trigger++) {
    const int x = (trigger == 0 ? 87 : 0) + offset;
    const int axis = 4 + trigger;

    if (DISPLAY_COLOR) {
      displayFillRect(x, x + 8, 6, 63, background);
    }

    displayDrawRect(x, x + 8, 6, 63, gray);
    const int height = mapRounded(output[axis], 0, 255, 0, 56);

    if (height) {
      displayFillRect(x + 1, x + 7, 7, 6 + height, ink[axis]);
    }

    displayPutHexByte(x + 8, 0, output[axis], ink[axis]);
  }

  // ink top-left coordinates from the PNGs; rows are one-stick, two-stick, Panther
  // columns follow buttonInfos: A, B, X, Y, Up, Down, Left, Right, Start, C, Z, D
  static const uint8_t buttonX[3][12] = {
      {64, 74, 55, 64, 0, 0, 0, 0, 57, 0, 0, 0},
      {64, 74, 55, 64, 0, 0, 0, 0, 45, 0, 0, 0},
      {55, 65, 47, 56, 0, 0, 0, 0, 42, 75, 67, 78}};
  static const uint8_t buttonY[3][12] = {
      {30, 21, 21, 12, 0, 0, 0, 0, 47, 0, 0, 0},
      {22, 13, 13, 4, 0, 0, 0, 0, 29, 0, 0, 0},
      {26, 21, 16, 11, 0, 0, 0, 0, 31, 16, 6, 4}};
  char *labels[12] = {"A", "B", "X", "Y", "", "", "", "", "S", "C", "Z", "D"};
  const uint16_t colors[12] = {red, blue, paletteSwatches[0][3].color, paletteSwatches[0][7].color, gray, gray, gray, gray, white, paletteSwatches[0][1].color, paletteSwatches[0][19].color, paletteSwatches[0][9].color}; // orange C, magenta Z, cyan D
  int layout = 0;

  if (panther) {
    layout = 2;
  } else if (secondStick) {
    layout = 1;
  }

  for (int button = 0; button < (panther ? NUM_PRIMARY_BUTTONS : NUM_COMMON_BUTTONS); button++) {
    if (button >= 4 && button < 8) {
      continue;
    }

    uint16_t buttonColor = colors[button];

    if (!inputs->pressed[button]) {
      if (!DISPLAY_COLOR) {
        continue;
      }

      // released glyphs keep their hue at one-quarter brightness
      const uint16_t dimRed = ((buttonColor >> 11) & 31u) / 4u;
      const uint16_t dimGreen = ((buttonColor >> 5) & 63u) / 4u;
      const uint16_t dimBlue = (buttonColor & 31u) / 4u;
      buttonColor = (dimRed << 11) | (dimGreen << 5) | dimBlue;
    }

    displayPutString(labels[button], 95 - buttonX[layout][button] + offset, 54 - buttonY[layout][button], buttonColor);
  }

  displayFlush();
}

static int runButtonTest(Menu *self)
{
  setMenuRedraw(false);
  copyMenuSettingsToRam(); // reflect menu edits in RAM, without writing settings flash

  controllerConfigureAxes();
  controllerClampSavedThresholds();

  while (!gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
    tight_loop_contents();
  }

  while (true) {
    if (!gpio_get(BOARD_BUTTON_A) && !gpio_get(BOARD_BUTTON_B) && !gpio_get(BOARD_BUTTON_X) && !gpio_get(BOARD_BUTTON_Y) && !gpio_get(BOARD_BUTTON_START)) {
      break;
    }

    pollRtcAndRefreshMenuClock();
    ButtonTestInputs inputs;
    readButtonTestInputs(&inputs);
    drawButtonTest(&inputs);
    sleep_ms(10);
  }

  // show the parent menu immediately, then resume its timer while waiting for release
  redrawMenu();
  setMenuRedraw(true);

  // don't let the exit chord activate an entry in the parent menu
  while (!gpio_get(BOARD_BUTTON_A) || !gpio_get(BOARD_BUTTON_B) || !gpio_get(BOARD_BUTTON_X) || !gpio_get(BOARD_BUTTON_Y) || !gpio_get(BOARD_BUTTON_START)) {
    pollRtcAndRefreshMenuClock();
    tight_loop_contents();
  }

  return 1;
}

static int calibrateStick(Menu *self)
{
  // use the settings and ADC channels belonging to the selected stick submenu
  AxisSettings *xAxis = &flashData.analog.x;
  AxisSettings *yAxis = &flashData.analog.y;
  uint xInput = BOARD_ADC_STICK_X_INPUT;
  uint yInput = BOARD_ADC_STICK_Y_INPUT;

  if (calibrateStick2) {
    xAxis = &flashData.analog.x2;
    yAxis = &flashData.analog.y2;
    xInput = controllerStickInputs[1][0];
    yInput = controllerStickInputs[1][1];
  }

  // draw stick calibration
  setMenuRedraw(false);

  while (!gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
  }

  displayClear();
  displayPutString(calibrateStick2 ? "Center Stick 2," : "Center Stick 1,", 82 + MENU_X_OFFSET, 34, color);
  displayPutString("then press A.", 80 + MENU_X_OFFSET, 22, color);
  displayFlush();

  sleep_ms(50);

  while (gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
  }

  adc_select_input(xInput); // X
  xAxis->center = adc_read();

  adc_select_input(yInput); // Y
  yAxis->center = adc_read();

  displayClear();
  displayPutString("Now fully rotate", 85 + MENU_X_OFFSET, 46, color);

  // the wider 2 needs one more pixel at the left edge to keep the last period onscreen
  displayPutString(calibrateStick2 ? "Stick 2 a few times." : "Stick 1 a few times.",
                   (calibrateStick2 ? 94 : 93) + MENU_X_OFFSET,
                   34,
                   color);
  displayFlush();

  xAxis->min = xAxis->center;
  xAxis->max = xAxis->center;
  yAxis->min = yAxis->center;
  yAxis->max = yAxis->center;

  bool prompt = true;
  uint32_t start = to_ms_since_boot(get_absolute_time());

  while ((to_ms_since_boot(get_absolute_time()) - start) < 4000 || gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();

    uint16_t xData;
    uint16_t yData;

    adc_select_input(xInput); // X
    xData = adc_read();

    adc_select_input(yInput); // Y
    yData = adc_read();

    if (xData < xAxis->min) {
      xAxis->min = xData;
    } else if (xData > xAxis->max) {
      xAxis->max = xData;
    }

    if (yData < yAxis->min) {
      yAxis->min = yData;
    } else if (yData > yAxis->max) {
      yAxis->max = yData;
    }

    if ((to_ms_since_boot(get_absolute_time()) - start) >= 4000 && prompt) {
      prompt = false;
      displayPutString("Press A", 67 + MENU_X_OFFSET, 19, color);
      displayPutString("when done.", 76 + MENU_X_OFFSET, 7, color);
      displayFlush();
    }
  }

  xAxis->calibrated = 1;
  yAxis->calibrated = 1;

  controllerConfigureAxes();
  controllerClampSavedThresholds();

  // write config values to flash
  settingsWriteFlash();

  setMenuRedraw(true);

  return (1);
}

static int calibrateTriggers(Menu *self)
{
  // draw trigger calibration
  setMenuRedraw(false);
  copyMenuSettingsToRam(); // retain pending menu edits before refreshing the calibration flags

  controllerConfigureAxes();
  controllerClampSavedThresholds();

  while (!gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
  }

  displayClear();
  displayPutString("Leave triggers idle,", 92 + MENU_X_OFFSET, 34, color);
  displayPutString("then press A.", 79 + MENU_X_OFFSET, 22, color);
  displayFlush();

  sleep_ms(500);

  while (gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
  }

  adc_select_input(BOARD_ADC_TRIGGER_L_INPUT); // L
  flashData.analog.l.min = adc_read();

  adc_select_input(BOARD_ADC_TRIGGER_R_INPUT); // R
  flashData.analog.r.min = adc_read();

  displayClear();
  displayPutString("Fully depress and", 89 + MENU_X_OFFSET, 38, color);
  displayPutString("hold both triggers.", 90 + MENU_X_OFFSET, 26, color);
  displayPutString("Then press A.", 80 + MENU_X_OFFSET, 14, color);
  displayFlush();

  // the idle confirmation must be released before accepting the full-travel press
  while (!gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
  }

  sleep_ms(500);

  while (gpio_get(BOARD_BUTTON_A)) {
    pollRtcAndRefreshMenuClock();
  }

  adc_select_input(BOARD_ADC_TRIGGER_L_INPUT); // lMax
  flashData.analog.l.max = adc_read();

  adc_select_input(BOARD_ADC_TRIGGER_R_INPUT); // rMax
  flashData.analog.r.max = adc_read();

  // retain which captured endpoint was released before sorting the stored bounds
  flashData.analog.l.invert = flashData.analog.l.min > flashData.analog.l.max;
  flashData.analog.r.invert = flashData.analog.r.min > flashData.analog.r.max;

  if (flashData.analog.l.min > flashData.analog.l.max) {
    uint temp = flashData.analog.l.min;
    flashData.analog.l.min = flashData.analog.l.max;
    flashData.analog.l.max = temp;
  }

  if (flashData.analog.r.min > flashData.analog.r.max) {
    uint temp = flashData.analog.r.min;
    flashData.analog.r.min = flashData.analog.r.max;
    flashData.analog.r.max = temp;
  }

  flashData.analog.l.calibrated = 1;
  flashData.analog.r.calibrated = 1;
  copySettingsToMenu(); // keep the menu's inversion toggles in step with calibration

  controllerConfigureAxes();
  controllerClampSavedThresholds();

  // write config values to flash
  settingsWriteFlash();

  setMenuRedraw(true);

  return (1);
}

static int saveAndExit(Menu *self)
{
  copyMenuSettingsToRam();

  controllerConfigureAxes();
  controllerClampSavedThresholds();
  return (0);
}

static int doNothing(Menu *self)
{
  return (1);
}

static int openDeadzoneMenu(Menu *self)
{
  if (currentMenu == stickConfig) {
    currentMenu = stickDeadzones;
  } else if (currentMenu == stick2Config) {
    currentMenu = stick2Deadzones;
  } else {
    currentMenu = triggerDeadzones;
  }

  currentNumEntries = currentMenu == triggerDeadzones ? TRIGGER_COUNT : DEADZONE_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int closeDeadzoneMenu(Menu *self)
{
  // reset this submenu before returning, just like the other Back entries
  for (int i = 0; i < currentNumEntries; i++) {
    currentMenu[i].selected = i == 0;
  }

  if (currentMenu == stickDeadzones) {
    currentMenu = stickConfig;
  } else if (currentMenu == stick2Deadzones) {
    currentMenu = stick2Config;
  } else {
    currentMenu = triggerConfig;
  }

  currentNumEntries = CONFIG_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int adjustAxisOption(Menu *self)
{
  Menu *config = stickConfig;
  Menu *deadzones = stickDeadzones;
  AxisSettings *first = &flashData.analog.x;
  AxisSettings *second = &flashData.analog.y;

  if (currentMenu == stick2Config || currentMenu == stick2Deadzones) {
    config = stick2Config;
    deadzones = stick2Deadzones;
    first = &flashData.analog.x2;
    second = &flashData.analog.y2;
  } else if (currentMenu == triggerConfig || currentMenu == triggerDeadzones) {
    config = triggerConfig;
    deadzones = triggerDeadzones;
    first = &flashData.analog.l;
    second = &flashData.analog.r;
  }

  const int direction = !gpio_get(BOARD_BUTTON_LEFT) ? -1 : 1;

  if (self == &config[CONFIG_SENSITIVITY]) {
    first->sensitivity = (first->sensitivity + direction + AXIS_SENSITIVITY_COUNT) % AXIS_SENSITIVITY_COUNT;
    second->sensitivity = first->sensitivity;
  } else if (self == &config[CONFIG_GATE]) {
    first->gate = (first->gate + direction + AXIS_GATE_COUNT) % AXIS_GATE_COUNT;
    second->gate = first->gate;
  } else if (self == &config[CONFIG_GATE_MODE]) {
    first->gateMode = first->gateMode == AXIS_GATE_SCALE ? AXIS_GATE_CLAMP : AXIS_GATE_SCALE;
    second->gateMode = first->gateMode;
  } else if (deadzones != triggerDeadzones && self == &deadzones[DEADZONE_SHAPE]) {
    first->deadzoneShape = first->deadzoneShape == AXIS_RADIAL ? AXIS_AXIAL : AXIS_RADIAL;
    second->deadzoneShape = first->deadzoneShape;
  } else if (self == &deadzones[deadzones == triggerDeadzones ? TRIGGER_MODE : DEADZONE_MODE]) {
    first->deadzoneMode = first->deadzoneMode == AXIS_SCALE ? AXIS_SNAP : AXIS_SCALE;
    second->deadzoneMode = first->deadzoneMode;
  }

  controllerConfigureAxes();
  controllerClampSavedThresholds();
  return (1);
}

static void recordStickPosition(uint8_t x, uint8_t y)
{
  float distance = 0;

  if (stickTrailCount) {
    const unsigned int previous = (stickTrailNext + STICK_TEST_DOTS - 1) % STICK_TEST_DOTS;
    const int dx = (int)x - stickTrail[previous].x;
    const int dy = (int)y - stickTrail[previous].y;

    if (!dx && !dy) {
      return;
    }

    distance = sqrtf(dx * dx + dy * dy);
  }

  // match FT0: displacement per sample in Maple units, not time-normalized velocity
  // green at 0, yellow at 16, red at 32 or more; only RGB565 quantizes the hue
  const float redDistance = 32.0f;

  if (distance > redDistance) {
    distance = redDistance;
  }

  const float fraction = distance / redDistance;
  const float red = fraction < 0.5f ? fraction * 2 : 1;
  const float green = fraction < 0.5f ? 1 : (1 - fraction) * 2;
  const uint16_t redBits = lroundf(red * 31);
  const uint16_t greenBits = lroundf(green * 63);

  stickTrail[stickTrailNext].x = x;
  stickTrail[stickTrailNext].y = y;
  stickTrail[stickTrailNext].color = (redBits << 11) | (greenBits << 5);
  stickTrailNext = (stickTrailNext + 1) % STICK_TEST_DOTS;

  if (stickTrailCount < STICK_TEST_DOTS) {
    stickTrailCount++;
  }
}

static void drawStickTest(unsigned int input, uint16_t rawX, uint16_t rawY, uint8_t x, uint8_t y)
{
  const AxisSettings *xAxis = input == 0 ? &flashData.analog.x : &flashData.analog.x2;
  const AxisSettings *yAxis = input == 0 ? &flashData.analog.y : &flashData.analog.y2;
  const int offset = MENU_X_OFFSET;
  const uint16_t white = 0xffff;

  displayWaitIdle();
  displayClear();
  displayDrawRect(32 + offset, 95 + offset, 0, 63, 0x94b2);

  // oldest first so the newest dot wins when several samples share an OLED pixel
  const unsigned int first = (stickTrailNext + STICK_TEST_DOTS - stickTrailCount) % STICK_TEST_DOTS;

  for (unsigned int i = 0; i < stickTrailCount; i++) {
    const unsigned int dot = (first + i) % STICK_TEST_DOTS;
    const uint8_t dotX = stickTrail[dot].x;
    const uint8_t dotY = stickTrail[dot].y;

    // 62x62 interior: 00..80..ff maps to screen 1..31..62, biased top-left
    const int pixelX = dotX <= 128 ? mapRounded(dotX, 0, 128, 94, 64) : mapRounded(dotX, 128, 255, 64, 33);
    const int pixelY = dotY <= 128 ? mapRounded(dotY, 0, 128, 62, 32) : mapRounded(dotY, 128, 255, 32, 1);
    displaySetPixel(pixelX + offset, pixelY, DISPLAY_COLOR ? stickTrail[dot].color : white);
  }

  displayPutString("Y", 28 + offset, 52, white);
  displayPutHex12(17 + offset, 57, yAxis->max, white);
  displayPutHex12(17 + offset, 51, yAxis->center, white);
  displayPutHex12(17 + offset, 45, yAxis->min, white);
  displayPutHex12(17 + offset, 39, rawY, white);
  displayPutHexByte(12 + offset, 33, y, white);

  displayPutString("X", 28 + offset, 20, white);
  displayPutHex12(17 + offset, 25, xAxis->max, white);
  displayPutHex12(17 + offset, 19, xAxis->center, white);
  displayPutHex12(17 + offset, 13, xAxis->min, white);
  displayPutHex12(17 + offset, 7, rawX, white);
  displayPutHexByte(12 + offset, 1, x, white);

  // tiny up/center/down markers identify the stored maximum, center and minimum
  for (int row = 0; row <= 32; row += 32) {
    displayFillRect(1 + offset, 1 + offset, 57 - row, 61 - row, 0x07fe);
    displayFillRect(0 + offset, 2 + offset, 60 - row, 60 - row, 0x07fe);
    displayFillRect(1 + offset, 1 + offset, 52 - row, 54 - row, 0x07e8);
    displayFillRect(0 + offset, 2 + offset, 53 - row, 53 - row, 0x07e8);
    displayFillRect(1 + offset, 1 + offset, 45 - row, 49 - row, 0x07fe);
    displayFillRect(0 + offset, 2 + offset, 46 - row, 46 - row, 0x07fe);
  }

  displayFlush();
}

static int runStickTest(Menu *self)
{
  const unsigned int input = currentMenu == stick2Config ? 1 : 0;
  const uint xInput = input == 0 ? BOARD_ADC_STICK_X_INPUT : controllerStickInputs[1][0];
  const uint yInput = input == 0 ? BOARD_ADC_STICK_Y_INPUT : controllerStickInputs[1][1];
  setMenuRedraw(false);
  copyMenuSettingsToRam();

  controllerConfigureAxes();
  controllerClampSavedThresholds();

  stickTrailNext = 0;
  stickTrailCount = 0;

  while (gpio_get(BOARD_BUTTON_B)) {
    pollRtcAndRefreshMenuClock();

    adc_select_input(xInput);
    const uint16_t rawX = adc_read();
    adc_select_input(yInput);
    const uint16_t rawY = adc_read();
    uint8_t x, y;
    controllerScaleStick(rawX, rawY, input, &x, &y, false);
    recordStickPosition(x, y);
    drawStickTest(input, rawX, rawY, x, y);
    sleep_ms(10);
  }

  displayWaitIdle();
  redrawMenu();
  setMenuRedraw(true);

  while (!gpio_get(BOARD_BUTTON_B)) {
    pollRtcAndRefreshMenuClock();
    tight_loop_contents();
  }

  return 1;
}

static void readAxisPreview(bool triggers, unsigned int input, bool threshold, AxisPreview *preview)
{
  if (triggers) {
    const uint channels[2] = {BOARD_ADC_TRIGGER_L_INPUT, BOARD_ADC_TRIGGER_R_INPUT};
    for (int side = 0; side < 2; side++) {
      const int physical = flashData.analog.swapLR ? 1 - side : side;
      adc_select_input(channels[physical]);
      const uint16_t raw = adc_read();
      preview->output[side] = controllerScaleTrigger(raw, physical, threshold);
      preview->zone[side] = controllerTriggerZone(raw, physical);
    }
  } else {
    adc_select_input(controllerStickInputs[input][0]);
    const uint16_t rawX = adc_read();
    adc_select_input(controllerStickInputs[input][1]);
    const uint16_t rawY = adc_read();
    controllerScaleStick(rawX, rawY, input, &preview->output[0], &preview->output[1], threshold);
    preview->zone[0] = controllerStickZone(rawX, rawY, input);
    preview->zone[1] = preview->zone[0];
  }
}

static void drawDeadzoneEditor(bool triggers, unsigned int input, bool outer, bool threshold, const AxisPreview *preview)
{
  displayClear();
  const int offset = MENU_X_OFFSET;
  const uint16_t cyan = paletteSwatches[0][9].color;
  const uint16_t green = paletteSwatches[0][7].color;
  const uint16_t blue = paletteSwatches[0][11].color;
  const uint16_t white = 0xffff;
  const uint16_t gray = 0x94b2;
  const AxisSettings *axis = input == 0 ? &flashData.analog.x : &flashData.analog.x2;

  if (triggers) {
    axis = &flashData.analog.l;
  }

  int percent = axis->deadzoneInner;

  if (threshold) {
    percent = axis->threshold;
  } else if (outer) {
    percent = axis->deadzoneOuter;
  }
  char value[5];
  snprintf(value, sizeof(value), "%d%%", percent);

  if (triggers) {
    for (int side = 0; side < 2; side++) {
      const uint8_t output = preview->output[side];
      const enum ControllerZone zone = preview->zone[side];
      uint16_t ink = white;
      if (zone == CONTROLLER_ZONE_INNER) {
        ink = green;
      } else if (zone == CONTROLLER_ZONE_OUTER) {
        ink = blue;
      }
      const int x = (side == 0 ? 85 : 0) + offset;
      const int band = (62 * percent + 50) / 100;
      const int height = mapRounded(output, 0, 255, 0, 62);
      displayDrawRect(x, x + 10, 0, 63, gray);

      if (band && !threshold) {
        displayFillRect(x + 1, x + 9, outer ? 63 - band : 1, outer ? 62 : band, cyan);
      }

      if (height) {
        displayFillRect(x + 1, x + 9, 1, height, ink);
      }

      if (threshold) {
        displayDrawHline(x + 1, 1 + (61 * percent + 50) / 100, 8, cyan);
      }

      displayPutHexByte(side == 0 ? 83 + offset : 22 + offset, 58, output, ink);
    }

    if (threshold) {
      // ink right edges match Outer/Deadzones at native X=36 and X=21
      displayPutString("Digital", 63 + offset, 8, white);
      displayPutStringOverlay("Thresholds", 73 + offset, -1, white);
    } else {
      displayPutString(outer ? "Outer" : "Inner", (outer ? 62 : 59) + offset, 8, white);
      displayPutStringOverlay("Deadzones", 74 + offset, -1, white);
    }

    displayPutString("L", 82 + offset, 30, white);
    displayPutString("R", 18 + offset, 30, white);
  } else {
    const uint8_t x = preview->output[0];
    const uint8_t y = preview->output[1];
    const enum ControllerZone zone = preview->zone[0];
    uint16_t ink = white;
    if (zone == CONTROLLER_ZONE_INNER) {
      ink = green;
    } else if (zone == CONTROLLER_ZONE_OUTER) {
      ink = blue;
    }

    // 48x48 outline with a 46x46 interior; even widths stay centered between pixels
    int thickness = (23 * percent + 50) / 100;

    if (percent && !thickness) {
      thickness = 1;
    }

    if (threshold) {
      displayDrawCircle(71 + offset, 38, thickness > 22 ? 22 : thickness, cyan);
    } else if (axis->deadzoneShape == AXIS_AXIAL) {
      if (outer) {
        displayFillRect(49 + offset, 94 + offset, 16, 61, cyan);

        if (thickness < 23) {
          displayFillRect(49 + thickness + offset, 94 - thickness + offset, 16 + thickness, 61 - thickness, 0);
        }
      } else if (thickness) {
        displayFillRect(72 - thickness + offset, 71 + thickness + offset, 16, 61, cyan);
        displayFillRect(49 + offset, 94 + offset, 39 - thickness, 38 + thickness, cyan);
      }
    } else {
      // sample a circle about the half-pixel center; outer zones fill its exterior
      const int diameter = 2 * (outer ? 23 - thickness : thickness);

      for (int row = 0; row < 46; row++) {
        for (int column = 0; column < 46; column++) {
          const int dx = 2 * column - 45;
          const int dy = 2 * row - 45;
          const bool inside = dx * dx + dy * dy <= diameter * diameter;

          if (outer ? !inside : inside) {
            displaySetPixel(49 + column + offset, 16 + row, cyan);
          }
        }
      }
    }

    displayDrawRect(48 + offset, 95 + offset, 15, 62, gray);
    const int dotX = 48 + offset + mapRounded(x, 0, 255, 46, 0);
    const int dotY = 15 + mapRounded(y, 0, 255, 46, 0);
    displayFillRect(dotX, dotX + 1, dotY, dotY + 1, ink);
    displayPutHexByte(46 + offset, 58, x, ink);
    displayPutHexByte(95 + offset, 9, y, ink);

    if (threshold) {
      displayPutString("Digital Threshold", 78 + offset, 0, white); // ink ends at native X=0
      if (!controllerThresholdMax[input]) {
        displayPutString("Clipped", 44 + offset, 38, white);
      }
    } else {
      displayPutString(outer ? "Outer" : "Inner", (outer ? 75 : 71) + offset, 0, white);
      displayPutString("deadzone", 46 + offset, 0, white);
    }
  }

  // center the ink between the trigger bars, or in the stick editor's right half
  const int regionMinX = triggers ? 11 : 0;
  const int regionMaxX = triggers ? 84 : 47;
  const int valueY = triggers ? 30 : 23;
  int minX, maxX;
  displayMeasureString(value, &minX, &maxX);
  const int valueX = (regionMinX + regionMaxX - minX - maxX) / 2 + offset;
  displayPutString(value, valueX, valueY, white);

  // four empty columns between each arrow's flat edge and the nearest text pixel
  displayDrawArrow(valueX + maxX + 5, valueY + 5, +1, white);
  displayDrawArrow(valueX + minX - 5, valueY + 5, -1, white);
  displayFlush();
}

static int editDeadzone(Menu *self)
{
  const bool threshold = currentMenu == stickConfig || currentMenu == stick2Config || currentMenu == triggerConfig;
  const bool triggers = currentMenu == triggerDeadzones || currentMenu == triggerConfig;
  const unsigned int input = currentMenu == stick2Deadzones || currentMenu == stick2Config ? 1 : 0;
  const bool outer = !threshold && self == &currentMenu[triggers ? TRIGGER_OUTER : DEADZONE_OUTER];
  AxisSettings *axis = input == 0 ? &flashData.analog.x : &flashData.analog.x2;
  AxisSettings *paired = input == 0 ? &flashData.analog.y : &flashData.analog.y2;

  if (triggers) {
    axis = &flashData.analog.l;
    paired = &flashData.analog.r;
  }

  uint8_t *width = &axis->deadzoneInner;

  if (threshold) {
    width = &axis->threshold;
  } else if (outer) {
    width = &axis->deadzoneOuter;
  }

  setMenuRedraw(false);
  copyMenuSettingsToRam();

  controllerConfigureAxes();
  controllerClampSavedThresholds();
  const int minimum = threshold ? 1 : 0;
  int maximum = 99 - (outer ? axis->deadzoneInner : axis->deadzoneOuter);

  if (threshold) {
    maximum = triggers ? 99 : controllerThresholdMax[input];
  }

  if (maximum < minimum) {
    maximum = minimum; // an erased direction can't be restored with a lower threshold
  }

  bool waitRelease = true;
  uint64_t nextAdjustment = 0;

  while (true) {
    pollRtcAndRefreshMenuClock();

    const bool a = !gpio_get(BOARD_BUTTON_A);
    const bool b = !gpio_get(BOARD_BUTTON_B);
    const bool up = !gpio_get(BOARD_BUTTON_UP);
    const bool down = !gpio_get(BOARD_BUTTON_DOWN);
    const bool left = !gpio_get(BOARD_BUTTON_LEFT);
    const bool right = !gpio_get(BOARD_BUTTON_RIGHT);

    if (waitRelease) {
      waitRelease = a || b || up || down || left || right;
    } else if (a || b) {
      break;
    } else {
      const uint64_t now = to_us_since_boot(get_absolute_time());
      int step = 0;

      if (up) {
        step = 1;
      } else if (down) {
        step = -1;
      } else if (left) {
        step = -5;
      } else if (right) {
        step = 5;
      }

      if (!step) {
        nextAdjustment = 0;
      } else if (now >= nextAdjustment) {
        int adjusted = *width + step;

        if (adjusted < minimum) {
          adjusted = minimum;
        }

        if (adjusted > maximum) {
          adjusted = maximum;
        }

        if (adjusted != *width) {
          *width = adjusted;
          paired->deadzoneInner = axis->deadzoneInner;
          paired->deadzoneOuter = axis->deadzoneOuter;
          paired->threshold = axis->threshold;

          controllerConfigureAxes();
          controllerClampSavedThresholds();
        }

        nextAdjustment = now + 60000; // retain the old editor's held-key repeat rate
      }
    }

    AxisPreview preview;
    readAxisPreview(triggers, input, threshold, &preview);
    drawDeadzoneEditor(triggers, input, outer, threshold, &preview);
    sleep_ms(10);
  }

  settingsWriteFlash();
  redrawMenu();
  setMenuRedraw(true);

  while (!gpio_get(BOARD_BUTTON_A) || !gpio_get(BOARD_BUTTON_B) || !gpio_get(BOARD_BUTTON_UP) || !gpio_get(BOARD_BUTTON_DOWN) || !gpio_get(BOARD_BUTTON_LEFT) || !gpio_get(BOARD_BUTTON_RIGHT)) {
    pollRtcAndRefreshMenuClock();
    tight_loop_contents();
  }

  return 1;
}

static void drawDateTimeEditor(const RtcDateTime *date, int selected)
{
  static const char *months[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
  char fields[6][12];
  strcpy(fields[0], months[date->month - 1]);
  snprintf(fields[1], sizeof(fields[1]), "%u", date->day);
  snprintf(fields[2], sizeof(fields[2]), "%u", date->year);
  snprintf(fields[3], sizeof(fields[3]), "%02u", date->hour);
  snprintf(fields[4], sizeof(fields[4]), "%02u", date->minute);
  snprintf(fields[5], sizeof(fields[5]), "%02u", date->second);

  displayClear();

  for (int row = 0; row < 2; row++) {
    int minX[3], maxX[3], width[3];
    const int firstGap = row == 0 ? 4 : 9;
    const int secondGap = row == 0 ? 3 : 9;
    int totalWidth = firstGap + secondGap;

    for (int field = 0; field < 3; field++) {
      displayMeasureString(fields[row * 3 + field], &minX[field], &maxX[field]);
      width[field] = maxX[field] - minX[field] + 1;
      totalWidth += width[field];
    }

    // center the visible ink, not the font's trailing blank columns
    const int centerX = row == 0 ? 48 : 47; // opposite half-pixel rounding matches the mockup
    int left = centerX - totalWidth / 2;
    const int textY = row == 0 ? 41 : 12;
    const int arrowTop = row == 0 ? 7 : 35;
    const int arrowBottom = row == 0 ? 27 : 56;

    for (int field = 0; field < 3; field++) {
      displayPutString(fields[row * 3 + field], 95 - left - maxX[field] + MENU_X_OFFSET, textY, 0xffff);

      if (row == 1 && field < 2) {
        displayPutString(":", 95 - (left + width[field] + 4) + MENU_X_OFFSET, textY, 0xffff);
      }

      if (selected == row * 3 + field) {
        const int center = left + (width[field] - 1) / 2 - (row == 0 && field == 0); // month arrows sit one pixel left in the mockup

        // filled 7x4 triangles, with only the active field's pair visible
        for (int y = 0; y < 4; y++) {
          for (int x = -y; x <= y; x++) {
            displaySetPixel(95 - center - x + MENU_X_OFFSET, 63 - arrowTop - y, 0xffff);
            displaySetPixel(95 - center - x + MENU_X_OFFSET, 63 - arrowBottom + y, 0xffff);
          }
        }
      }

      left += width[field] + (field == 0 ? firstGap : secondGap);
    }
  }

  displayFlush();
}

static void adjustDateTime(RtcDateTime *date, int field, int step)
{
  static const uint8_t monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

  switch (field) {
  case DATE_MONTH:
    date->month = (date->month - 1 + step + 12) % 12 + 1;
    break;
  case DATE_YEAR:
    date->year = 1998 + (date->year - 1998 + step + 100) % 100;
    break;
  case TIME_HOUR:
    date->hour = (date->hour + step + 24) % 24;
    break;
  case TIME_MINUTE:
    date->minute = (date->minute + step + 60) % 60;
    break;
  case TIME_SECOND:
    date->second = (date->second + step + 60) % 60;
    break;
  }

  const int days = monthDays[date->month - 1] + (date->month == 2 && date->year % 4 == 0);

  if (field == DATE_DAY) {
    date->day = (date->day - 1 + step + days) % days + 1;
  } else if (date->day > days) {
    date->day = days;
  }
}

static int editDateTime(Menu *self)
{
  setMenuRedraw(false);
  RtcDateTime date;
  vmuTimerReadSnapshot(&date);

  // an unset hardware calendar can contain zero or out-of-range fields
  if (date.year < 1998 || date.year > 2097) {
    date.year = 1998;
  }

  if (date.month < 1 || date.month > 12) {
    date.month = 1;
  }

  date.day = date.day ? date.day : 1;
  date.hour = date.hour < 24 ? date.hour : 0;
  date.minute = date.minute < 60 ? date.minute : 0;
  date.second = date.second < 60 ? date.second : 0;
  date.weekday = 0;
  adjustDateTime(&date, DATE_MONTH, 0);

  int selected = DATE_MONTH;
  bool waitRelease = true;

  while (true) {
    pollRtcAndRefreshMenuClock();
    const bool a = !gpio_get(BOARD_BUTTON_A);
    const bool b = !gpio_get(BOARD_BUTTON_B);
    const bool up = !gpio_get(BOARD_BUTTON_UP);
    const bool down = !gpio_get(BOARD_BUTTON_DOWN);
    const bool left = !gpio_get(BOARD_BUTTON_LEFT);
    const bool right = !gpio_get(BOARD_BUTTON_RIGHT);

    // release lockout keeps rendering, but does not accept a second action
    if (waitRelease) {
      waitRelease = a || b || up || down || left || right;
      drawDateTimeEditor(&date, selected);
      sleep_ms(10);
      continue;
    }

    // save/exit wins first, then row change, field selection, and adjustment
    if (b || (a && selected >= TIME_HOUR)) {
      break;
    } else if (a) {
      selected = TIME_HOUR;
      waitRelease = true;
    } else if (left || right) {
      const int first = selected >= TIME_HOUR ? TIME_HOUR : DATE_MONTH;
      const int last = first + 2;

      // Right wins a simultaneous Left/Right press, matching the other selectors
      if (right) {
        selected = selected == last ? first : selected + 1;
      } else {
        selected = selected == first ? last : selected - 1;
      }

      waitRelease = true;
    } else if (up || down) {
      adjustDateTime(&date, selected, up ? 1 : -1);
      waitRelease = true;
    }

    drawDateTimeEditor(&date, selected);
    sleep_ms(10);
  }

  vmuTimerQueueTimeWrite(&date);
  vmuTimerRefreshRtc(); // Maple is parked; commit now or leave a failed write queued for retry
  pollRtcAndRefreshMenuClock();
  redrawMenu();
  setMenuRedraw(true);

  while (!gpio_get(BOARD_BUTTON_A) || !gpio_get(BOARD_BUTTON_B) || !gpio_get(BOARD_BUTTON_UP) || !gpio_get(BOARD_BUTTON_DOWN) || !gpio_get(BOARD_BUTTON_LEFT) || !gpio_get(BOARD_BUTTON_RIGHT)) {
    pollRtcAndRefreshMenuClock();
    tight_loop_contents();
  }

  return 1;
}

static int openOledMenu(Menu *self)
{
  currentMenu = oledMenu;
  currentNumEntries = OLED_MENU_COUNT;
  menuScrollOffset = 0;
  return 1;
}

static int openStatusMenu(Menu *self)
{
  // read silicon identity, not the saved CPU flag or configured board package
  const uint part = (sysinfo_hw->chip_id & SYSINFO_CHIP_ID_PART_BITS) >> SYSINFO_CHIP_ID_PART_LSB;

  if (part == 2u) {
    strcpy(statusMenu[STATUS_MCU].name, "MCU:        RP2040");
#if PICO_RP2350
  } else if (part == 4u) {
    strcpy(statusMenu[STATUS_MCU].name, sysinfo_hw->package_sel & SYSINFO_PACKAGE_SEL_BITS ? "MCU:      RP2350A" : "MCU:      RP2350B");
#endif
  } else {
    strcpy(statusMenu[STATUS_MCU].name, "MCU:      Unknown");
  }

  for (int i = 0; i < STATUS_COUNT; i++) {
    statusMenu[i].selected = i == STATUS_MCU;
  }

  currentMenu = statusMenu;
  currentNumEntries = STATUS_COUNT;
  menuScrollOffset = 0;
  return 1;
}

static int openInGameMenuSettings(Menu *self)
{
  currentMenu = inGameMenu;
  currentNumEntries = IN_GAME_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int openPageSwapMenu(Menu *self)
{
  currentMenu = pageSwapMenu;
  currentNumEntries = PAGE_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int openAutoresetMenu(Menu *self)
{
  currentMenu = autoResetMenu;
  currentNumEntries = AUTO_RESET_COUNT;
  menuScrollOffset = 0;
  return (1);
}

static int adjustSystemOption(Menu *self)
{
  const bool left = !gpio_get(BOARD_BUTTON_LEFT);
  const bool right = !gpio_get(BOARD_BUTTON_RIGHT);

  if (self == &inGameMenu[IN_GAME_COMBO]) {
    if (left) {
      flashData.sys.menuCombo = (flashData.sys.menuCombo + MENU_COMBO_COUNT - 1) % MENU_COMBO_COUNT;
    } else {
      flashData.sys.menuCombo = (flashData.sys.menuCombo + 1) % MENU_COMBO_COUNT;
    }
  } else if (self == &pageSwapMenu[PAGE_COMBO]) {
    if (left) {
      flashData.sys.pageButtonCombo = (flashData.sys.pageButtonCombo + PAGE_COMBO_COUNT - 1) % PAGE_COMBO_COUNT;
    } else {
      flashData.sys.pageButtonCombo = (flashData.sys.pageButtonCombo + 1) % PAGE_COMBO_COUNT;
    }
  } else if (self == &inGameMenu[IN_GAME_HOLD]) {
    // time adjustments use Left/Right only; A doesn't change the value
    if (left && flashData.sys.menuComboTimer250ms > 2) {
      flashData.sys.menuComboTimer250ms--;
    } else if (right && flashData.sys.menuComboTimer250ms < 40) {
      flashData.sys.menuComboTimer250ms++;
    }
  } else if (self == &autoResetMenu[AUTO_RESET_TIMEOUT]) {
    if (left && flashData.sys.autoResetTimer2s > 1) {
      flashData.sys.autoResetTimer2s--;
    } else if (right && flashData.sys.autoResetTimer2s < 255) {
      flashData.sys.autoResetTimer2s++;
    }
  } else if (self == &turboMenu[TURBO_RATE]) {
    if (left && flashData.sys.turboRate > 1) {
      flashData.sys.turboRate--;
    } else if (right && flashData.sys.turboRate < 60) {
      flashData.sys.turboRate++;
    }
  } else if (self == &oledMenu[OLED_MENU_VMU_NUMBER]) {
    flashData.vmu.showNumber = (flashData.vmu.showNumber + VMU_NUMBER_MODE_COUNT + (left ? -1 : 1)) % VMU_NUMBER_MODE_COUNT;
  } else if (self == &beepMenu[BEEP_MODE]) {
    flashData.sys.startupBeepMode = (flashData.sys.startupBeepMode + STARTUP_BEEP_MODE_COUNT + (left ? -1 : 1)) % STARTUP_BEEP_MODE_COUNT;
  } else if (self == &socdMenu[SOCD_MODE]) {
    flashData.sys.socdMode = (flashData.sys.socdMode + SOCD_COUNT + (left ? -1 : 1)) % SOCD_COUNT;
  } else if (self == &micMenu[MIC_GAIN]) {
    if (left && flashData.sys.micGain > 8) {
      flashData.sys.micGain -= 2;
    } else if (right && flashData.sys.micGain < 32) {
      flashData.sys.micGain += 2;
    }
  } else if (self == &controllerType[TYPE_ARCADE_PRIORITY]) {
    flashData.sys.arcadePriority = (flashData.sys.arcadePriority + PRIORITY_COUNT + (left ? -1 : 1)) % PRIORITY_COUNT;
  } else if (self == &controllerType[TYPE_TWIN_PRIORITY]) {
    flashData.sys.twinPriority = (flashData.sys.twinPriority + PRIORITY_COUNT + (left ? -1 : 1)) % PRIORITY_COUNT;
  }

  return (1);
}

static int openMicMenu(Menu *self)
{
  currentMenu = micMenu;
  currentNumEntries = MIC_MENU_COUNT;
  menuScrollOffset = 0;
  return 1;
}

static int openBeepMenu(Menu *self)
{
  currentMenu = beepMenu;
  currentNumEntries = BEEP_MENU_COUNT;
  menuScrollOffset = 0;
  return 1;
}

static int openTurboMenu(Menu *self)
{
  currentMenu = turboMenu;
  currentNumEntries = TURBO_COUNT;
  menuScrollOffset = 0;
  return 1;
}

static int openSocdMenu(Menu *self)
{
  currentMenu = socdMenu;
  currentNumEntries = SOCD_MENU_COUNT;
  menuScrollOffset = 0;
  return 1;
}

static int cyclePeripheral(Menu *self)
{
  Menu *options = self == &peripheralMenu[PERIPH_SLOT1] ? slot1Options : slot2Options;
  const int direction = !gpio_get(BOARD_BUTTON_LEFT) ? -1 : 1;
  int choice = 0;

  while (!options[choice].selected) {
    choice++;
  }

  options[choice].selected = false;
  do {
    choice = (choice + direction + PERIPHERAL_COUNT) % PERIPHERAL_COUNT;
  } while (!options[choice].selectable);
  options[choice].selected = true;
  return (1);
}

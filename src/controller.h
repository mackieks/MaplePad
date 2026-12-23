#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "maple/protocol.h"
#include "settings.h"

typedef struct PacketControllerCondition {
  uint32_t Condition;
  uint8_t LeftTrigger;
  uint8_t RightTrigger;
  uint8_t ButtonsHigh;
  uint8_t ButtonsLow;
  uint8_t JoyY2;
  uint8_t JoyX2;
  uint8_t JoyY;
  uint8_t JoyX;
} PacketControllerCondition;

typedef struct FControllerPacket {
  PacketHeader Header;
  PacketControllerCondition Controller;
  uint8_t Checksum;
} __attribute__((packed)) FControllerPacket;

_Static_assert(sizeof(PacketControllerCondition) == 12u, "PacketControllerCondition wire size");
_Static_assert(sizeof(FControllerPacket) == 17u, "FControllerPacket wire size");

// analog axes report 80h at rest
#define MAPLE_AXIS_CENTER 0x80u

// positions in buttonInfos; every identity wires the first NUM_COMMON_BUTTONS
enum ButtonIndex {
  BUTTON_A,
  BUTTON_B,
  BUTTON_X,
  BUTTON_Y,
  BUTTON_UP,
  BUTTON_DOWN,
  BUTTON_LEFT,
  BUTTON_RIGHT,
  BUTTON_START,
  BUTTON_C,
  BUTTON_Z,
  BUTTON_D,
  BUTTON_UP2,
  BUTTON_DOWN2,
  BUTTON_LEFT2,
  BUTTON_RIGHT2
};

#define NUM_COMMON_BUTTONS BUTTON_C
#define NUM_PRIMARY_BUTTONS BUTTON_UP2
#define NUM_BUTTONS (BUTTON_RIGHT2 + 1)

typedef struct ButtonInfo {
  int pin;
  int mapleMask;
} ButtonInfo;

enum ControllerZone {
  CONTROLLER_ZONE_INNER,
  CONTROLLER_ZONE_ACTIVE,
  CONTROLLER_ZONE_OUTER
};

extern ButtonInfo buttonInfos[NUM_BUTTONS];
extern const int controllerStickInputs[2][2];

// zero means shaping has erased a nominal direction; even 1% cannot restore it
extern uint8_t controllerThresholdMax[2];

bool controllerNeedsCalibration(void);

// configure GPIO/ADC roles only with Maple stopped
void controllerSetupInputs(void);
void controllerCheckTurbo(void);
void controllerSoftResetIrq(void);
void controllerResetActivityTimer(void);
void controllerInitReplies(void);
void controllerResetInputHistory(void); // Maple parked; keep turbo assignments across menu visits

// derive cached transforms with Maple stopped; input indices are 0 or 1
void controllerConfigureAxes(void);
// call after deriving transforms; cap saved thresholds and cache their scaled values
void controllerClampSavedThresholds(void);

// threshold preview keeps continuous motion below the threshold, then snaps
void controllerScaleStick(uint16_t rawX, uint16_t rawY, unsigned int stick,
                          uint8_t *x, uint8_t *y, bool thresholdPreview);
uint8_t controllerScaleTrigger(uint16_t sample, unsigned int trigger, bool thresholdPreview);

// active-high Up/Down/Left/Right in bits 0..3; resolve priority before SOCD
uint8_t controllerMergeDpad(uint8_t physical, uint8_t x, uint8_t y, uint8_t priority);
enum ControllerZone controllerStickZone(uint16_t rawX, uint16_t rawY, unsigned int stick);
enum ControllerZone controllerTriggerZone(uint16_t sample, unsigned int trigger);
// core 1: true means a reply (including an error) was prepared in fixed storage
// the reply remains valid until the next Maple request
bool controllerExecuteRequest(const MapleRequest *request, MapleReply *reply);

_Static_assert(offsetof(PacketControllerCondition, JoyY2) == 8u, "PacketControllerCondition.JoyY2 wire offset");
_Static_assert(offsetof(FControllerPacket, Checksum) == 16u, "FControllerPacket.Checksum wire offset");

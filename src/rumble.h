#pragma once

// the motor PWM timer runs every 500us on core 0
#define RUMBLE_TIMER_INTERVAL_US 500

#include <stdbool.h>
#include "pico/time.h"
#include "maple/protocol.h"

typedef struct PacketPuruPuruInfo {
  uint32_t Func;
  uint8_t FMax;
  uint8_t FMin;
  uint8_t VSet1;
  uint8_t VSet0;
} PacketPuruPuruInfo;

typedef struct PacketPuruPuruCondition {
  uint32_t Func;
  uint8_t Inc;
  uint8_t Freq;
  uint8_t POW;
  uint8_t CTRL;
} PacketPuruPuruCondition;

typedef struct PacketPuruPuruAutoStop {
  uint8_t Padding;
  uint8_t AST;
  uint16_t ASR;
} PacketPuruPuruAutoStop;

typedef struct PuruPuruBlockReadPacket {
  uint32_t Func;
  uint32_t Address;
  PacketPuruPuruAutoStop Data;
} PuruPuruBlockReadPacket;

typedef struct FPuruPuruInfoPacket {
  PacketHeader Header;
  PacketPuruPuruInfo Info;
  uint8_t Checksum;
} __attribute__((packed)) FPuruPuruInfoPacket;

typedef struct FPuruPuruConditionPacket {
  PacketHeader Header;
  PacketPuruPuruCondition Condition;
  uint8_t Checksum;
} __attribute__((packed)) FPuruPuruConditionPacket;

typedef struct FPuruPuruBlockReadResponsePacket {
  PacketHeader Header;
  PuruPuruBlockReadPacket PuruPuruBlockRead;
  uint8_t Checksum;
} __attribute__((packed)) FPuruPuruBlockReadResponsePacket;

_Static_assert(sizeof(PacketPuruPuruInfo) == 8u, "PacketPuruPuruInfo wire size");
_Static_assert(sizeof(PacketPuruPuruCondition) == 8u, "PacketPuruPuruCondition wire size");
_Static_assert(sizeof(PacketPuruPuruAutoStop) == 4u, "PacketPuruPuruAutoStop wire size");
_Static_assert(sizeof(PuruPuruBlockReadPacket) == 12u, "PuruPuruBlockReadPacket wire size");
_Static_assert(sizeof(FPuruPuruInfoPacket) == 13u, "FPuruPuruInfoPacket wire size");
_Static_assert(sizeof(FPuruPuruConditionPacket) == 13u, "FPuruPuruConditionPacket wire size");
_Static_assert(sizeof(FPuruPuruBlockReadResponsePacket) == 17u, "FPuruPuruBlockReadResponsePacket wire size");

// Sega FT8_080e: CTRL holds VN/CNT; POW holds INH/Ppow/EXH/Mpow
// auto-stop duration is (AST + 1) * 250 ms; ASR selects the source to update
void rumbleInitReplies(void);
void rumbleInitSharedState(void);
// core 1: true means a reply (including an error) was prepared in fixed storage
// the reply remains valid until the next Maple request
bool rumbleExecuteRequest(const MapleRequest *request, MapleReply *reply);
bool rumbleUpdateMotorTimer(struct repeating_timer *timer);
// core 0 with Maple parked and timer stopped; caller has already stopped PWM
void rumbleClearCommandsForMenu(void);

_Static_assert(offsetof(PacketPuruPuruAutoStop, AST) == 1u, "PacketPuruPuruAutoStop.AST wire offset");
_Static_assert(offsetof(PacketPuruPuruAutoStop, ASR) == 2u, "PacketPuruPuruAutoStop.ASR wire offset");
_Static_assert(offsetof(PuruPuruBlockReadPacket, Data) == 8u, "PuruPuruBlockReadPacket.Data wire offset");
_Static_assert(offsetof(PacketPuruPuruInfo, FMax) == 4u, "PacketPuruPuruInfo.FMax wire offset");
_Static_assert(offsetof(PacketPuruPuruInfo, FMin) == 5u, "PacketPuruPuruInfo.FMin wire offset");
_Static_assert(offsetof(PacketPuruPuruInfo, VSet1) == 6u, "PacketPuruPuruInfo.VSet1 wire offset");
_Static_assert(offsetof(PacketPuruPuruInfo, VSet0) == 7u, "PacketPuruPuruInfo.VSet0 wire offset");
_Static_assert(offsetof(PacketPuruPuruCondition, Inc) == 4u, "PacketPuruPuruCondition.Inc wire offset");
_Static_assert(offsetof(PacketPuruPuruCondition, CTRL) == 7u, "PacketPuruPuruCondition.CTRL wire offset");

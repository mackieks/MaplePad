#pragma once

#include <stdbool.h>
#include "maple/protocol.h"
#include "rv3028.h"

typedef struct PacketTimerCondition {
  uint32_t Func;
  uint8_t Reserved0;
  uint8_t Reserved1;
  uint8_t Reserved2;
  uint8_t BT;
} PacketTimerCondition;

typedef struct TimerBlockReadPacket {
  // SH-4's little-endian year is reversed with its containing Maple word
  uint32_t Func;
  uint8_t Day;
  uint8_t Month;
  uint8_t YearHigh;
  uint8_t YearLow;
  uint8_t DayOfWeek;
  uint8_t Second;
  uint8_t Minute;
  uint8_t Hour;
} TimerBlockReadPacket;

typedef struct FTimerConditionPacket {
  PacketHeader Header;
  PacketTimerCondition Condition;
  uint8_t Checksum;
} __attribute__((packed)) FTimerConditionPacket;

typedef struct FTimerBlockReadResponsePacket {
  PacketHeader Header;
  TimerBlockReadPacket TimerBlockRead;
  uint8_t Checksum;
} __attribute__((packed)) FTimerBlockReadResponsePacket;

_Static_assert(sizeof(PacketTimerCondition) == 8u, "PacketTimerCondition wire size");
_Static_assert(sizeof(TimerBlockReadPacket) == 12u, "TimerBlockReadPacket wire size");
_Static_assert(sizeof(FTimerConditionPacket) == 13u, "FTimerConditionPacket wire size");
_Static_assert(sizeof(FTimerBlockReadResponsePacket) == 17u, "FTimerBlockReadResponsePacket wire size");

#define BUZZER_CLOCK_HZ 1000000u

extern bool rtcPresent; // startup probe result, not a saved settings flag

// core 0 owns RTC/PWM hardware; the snapshot can be read from either core
void vmuTimerInit(void);
void vmuTimerApplyPendingBuzzer(void);

// core 0, once at boot after PWM setup and pending commands are cleared
// the ordinary core-0 buzzer loop stops the note after 1s. Random mode usually stays silent
void vmuTimerStartupBeep(void);

void vmuTimerPollRtc(void);
void vmuTimerRefreshRtc(void); // force a poll/write now on core 0
void vmuTimerReadSnapshot(RtcDateTime *date);
bool vmuTimerQueueTimeWrite(const RtcDateTime *date); // validate and queue a calendar write, without I2C
void vmuTimerStopBuzzer(void);                        // clear pending commands and stop PWM on core 0
void vmuTimerInitReplies(void);
// core 1: true means a reply (including an error) was prepared in fixed storage
// the reply remains valid until the next Maple request
bool vmuTimerExecuteRequest(const MapleRequest *request, MapleReply *reply);

_Static_assert(offsetof(TimerBlockReadPacket, YearHigh) == 6u, "TimerBlockReadPacket.YearHigh wire offset");
_Static_assert(offsetof(TimerBlockReadPacket, YearLow) == 7u, "TimerBlockReadPacket.YearLow wire offset");
_Static_assert(offsetof(TimerBlockReadPacket, DayOfWeek) == 8u, "TimerBlockReadPacket.DayOfWeek wire offset");

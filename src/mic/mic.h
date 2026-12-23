#pragma once

#include "maple/protocol.h"
#include <stdbool.h>

#define MIC_SAMPLE_CAPACITY 240u
#define MIC_FREE_STATUS_BYTES 172u

_Static_assert(
    MIC_FREE_STATUS_BYTES <= MAPLE_FREE_DEVICE_STATUS_CAPACITY && MIC_FREE_STATUS_BYTES % 4u == 0u,
    "SIP free status must fit shared storage in complete Maple words");

typedef struct PacketMicSamples {
  uint32_t Func;
  uint8_t SampleCount;
  uint8_t Reserved;
  uint8_t Gain;
  uint8_t Status;
} PacketMicSamples;

typedef struct FMicSamplesPacket {
  PacketHeader Header;
  PacketMicSamples Samples;
  uint8_t Data[MIC_SAMPLE_CAPACITY * 2u];

  // for shorter replies the checksum occupies the byte after their data
  uint8_t Checksum;
} __attribute__((packed)) FMicSamplesPacket;

_Static_assert(sizeof(PacketMicSamples) == 8u && offsetof(PacketMicSamples, SampleCount) == 4u &&
                   offsetof(PacketMicSamples, Status) == 7u,
               "SIP sample metadata layout");
_Static_assert(sizeof(FMicSamplesPacket) == 493u && offsetof(FMicSamplesPacket, Data) == 12u,
               "Maximum SIP sample frame storage");

// SIP section 2.7.5 field order in host memory. The builder reverses each
// diagnostic word once, after assigning these named fields, before TX
typedef struct PacketMicDiagnostic {
  uint8_t CREG0;
  uint8_t CREG1;
  uint8_t CREG2;
  uint8_t SCREG;
  uint8_t ADCREG0;
  uint8_t ADCREG1;
  uint8_t SDSREG;
  uint8_t LREG;
  uint8_t ReceiveCommand;
  uint8_t ErrorPoint;
  uint8_t Reserved;
  uint8_t ErrorYesNo;
} PacketMicDiagnostic;

typedef struct FMicTestModePacket {
  PacketHeader Header;
  PacketMicSamples Samples;
  PacketMicDiagnostic Diagnostic;
  uint8_t Checksum;
} __attribute__((packed)) FMicTestModePacket;

_Static_assert(sizeof(PacketMicDiagnostic) == 12u && offsetof(PacketMicDiagnostic, SCREG) == 3u &&
                   offsetof(PacketMicDiagnostic, ADCREG0) == 4u &&
                   offsetof(PacketMicDiagnostic, ReceiveCommand) == 8u &&
                   offsetof(PacketMicDiagnostic, ErrorYesNo) == 11u,
               "SIP diagnostic host field layout");
_Static_assert(sizeof(FMicTestModePacket) == 25u &&
                   offsetof(FMicTestModePacket, Diagnostic) == 12u &&
                   offsetof(FMicTestModePacket, Checksum) == 24u,
               "SIP Test_Mode frame layout");

void micInitReplies(void);
void micResetCapture(bool enabled);
void micPauseCapture(void);
// core 1, from the DMA IRQ or with interrupts disabled
void micStoreSamples(const uint16_t *input, unsigned int count);
// accepts at most I2S_DMA_SAMPLES raw words; stopped recording skips conversion
void micStoreI2sSamples(const uint32_t *words, unsigned int count);
void micDiscardStagingAudio(void);
// core 1: true means a reply (including an error) was prepared in fixed storage
// the reply remains valid until the next Maple request
bool micExecuteRequest(const MapleRequest *request, MapleReply *reply);
bool micSampleReplyValid(const MapleRequest *request, const MapleReply *reply);

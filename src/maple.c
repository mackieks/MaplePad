#include "maple.h"
#include "controller.h"
#include "vmu/vmu.h"
#include "vmu/vmu_lcd.h"
#include "vmu/vmu_timer.h"
#include "rumble.h"
#include "mic/mic.h"
#include "mic/i2s.h"
#include "settings.h"
#include "maple/maple_frame.h"
#include "maple/maple_transport.h"
#include "maple/reply.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"
#include <assert.h>
#include <string.h>

#define MAPLE_BLOCK_WRITE_PAUSE_GRACE_US 1000000u

static uint8_t requestFrame[MAPLE_FRAME_MAX_BYTES] __attribute__((aligned(4)));
static FInfoPacket PeripheralInfoPacket[2];
static FAllInfoPacket PeripheralAllInfoPacket[2];
// pause handshake: core 0 sets maplePauseRequested, core 1 answers with maplePaused
static bool maplePauseRequested;
static bool maplePaused;

// one retry record for the controller and each of its two peripheral slots
static MapleReplyHistory replyHistories[3];

static MapleReplyHistory *replyHistory(uint8_t address);

static uint8_t configuredPeripheral(uint8_t address);
static bool parseRequest(size_t size, MapleRequest *request);
static bool dispatch(const MapleRequest *request, MapleReply *reply);

void mapleCore1Entry(void)
{
  bool blockWriteInProgress = false;
  uint32_t blockWriteDeadline = 0u;
  bool microphoneEnabled = settingsEitherSlotIs(PERIPHERAL_MICROPHONE);

  if (microphoneEnabled) {
    i2sInit();
  }

  micResetCapture(microphoneEnabled);

  while (true) {
    size_t size = 0u;
    const MapleTransportResult received = mapleTransportReceive(requestFrame, sizeof(requestFrame), &size, &maplePauseRequested, blockWriteInProgress ? blockWriteDeadline : 0u);

    // acknowledge the menu pause only after capture and bus hardware are quiet
    if (received == MAPLE_TRANSPORT_PAUSED) {
      mapleTransportPause();
      micPauseCapture();
      __atomic_store_n(&maplePaused, true, __ATOMIC_RELEASE);

      // sleep until mapleResume() clears the request and wakes us with __sev()
      while (__atomic_load_n(&maplePauseRequested, __ATOMIC_ACQUIRE)) {
        __wfe();
      }

      // the menu may have changed the slots
      microphoneEnabled = settingsEitherSlotIs(PERIPHERAL_MICROPHONE);

      if (microphoneEnabled) {
        i2sInit();
      }

      micResetCapture(microphoneEnabled);
      mapleTransportResetRx();
      __atomic_store_n(&maplePaused, false, __ATOMIC_RELEASE);
      blockWriteInProgress = false;
      continue;
    }

    if (received != MAPLE_TRANSPORT_OK) {
      continue;
    }

    // decode and dispatch one complete request before preparing the reply
    MapleRequest request;
    MapleReply reply = {0};

    if (!parseRequest(size, &request)) {
      mapleTransportResetRx();
      continue;
    }

    const bool replyReady = dispatch(&request, &reply);

    if (!replyReady || !reply.frame) {
      mapleTransportResetRx();
      continue;
    }

    const uint8_t peripheral = configuredPeripheral(request.header.Destination);
    const bool micSamples = peripheral == PERIPHERAL_MICROPHONE && micSampleReplyValid(&request, &reply);

    if (reply.length < 5u || reply.length > MAPLE_FRAME_MAX_BYTES || (reply.length != MAPLE_FRAME_BYTES(reply.frame[0]) && !micSamples)) {
      mapleTransportResetRx();
      continue;
    }

    // address and checksum the actual frame that will go on the wire
    if ((request.header.Destination & ADDRESS_PERIPHERAL_MASK) != ADDRESS_CONTROLLER) {
      reply.frame[1] = request.header.Destination & ADDRESS_PERIPHERAL_MASK;
    }

    mapleFrameApplyPort(reply.frame, request.header.Origin);

    if (!mapleFrameSetChecksum(reply.frame, reply.length)) {
      mapleTransportResetRx();
      continue;
    }

    if (request.header.Command != CMD_RESPOND_SEND_AGAIN) {
      // SIP discards transmitted samples: host retry after a sample read is
      // prohibited (03_SIP102e section 2.2.2), including an empty read
      if (micSamples) {
        replyHistory(request.header.Destination)->lastReply.length = 0u;
      } else {
        mapleReplyRemember(replyHistory(request.header.Destination), &reply);
      }
    }

    // keep failed transmissions eligible for retry, then finish any VMU bookkeeping
    const MapleTransportResult result = mapleTransportTransmit(reply.frame, reply.length);

    if (result == MAPLE_TRANSPORT_OK && peripheral == PERIPHERAL_VMU && request.function == FUNC_MEMORY_CARD) {
      if (request.header.Command == CMD_BLOCK_WRITE) {
        blockWriteInProgress = true;

        // a missing BLOCK_COMPLETE must not lock out the menu forever
        blockWriteDeadline = time_us_32() + MAPLE_BLOCK_WRITE_PAUSE_GRACE_US;
      } else if (request.header.Command == CMD_BLOCK_COMPLETE) {
        blockWriteInProgress = false;
      }
    }

    if (peripheral == PERIPHERAL_VMU && request.header.Command == CMD_BLOCK_READ && request.function == FUNC_MEMORY_CARD) {
      vmuFinishBlockReadTransmit(result == MAPLE_TRANSPORT_OK);
    }
  }
}

void mapleRequestPause(void)
{
  __atomic_store_n(&maplePauseRequested, true, __ATOMIC_SEQ_CST);
}

bool mapleIsPaused(void)
{
  return __atomic_load_n(&maplePaused, __ATOMIC_ACQUIRE);
}

void mapleResume(void)
{
  // the cleared request must be visible before the event wakes core 1
  __atomic_store_n(&maplePauseRequested, false, __ATOMIC_SEQ_CST);
  __sev();
}

static uint8_t configuredPeripheral(uint8_t address)
{
  switch (address & ADDRESS_PERIPHERAL_MASK) {
  case ADDRESS_SLOT1:
    return flashData.sys.slot1PeriphType;

  case ADDRESS_SLOT2:
    return flashData.sys.slot2PeriphType;

  default:
    return PERIPHERAL_NONE;
  }
}

// what each peripheral reports in DeviceInfo; AllDeviceInfo appends its Free Device Status text
static const PacketDeviceInfo vmuDeviceInfo = {
    .Func = FUNC_MEMORY_CARD | FUNC_LCD | FUNC_TIMER,
    .FuncData = {0x7e7e3f40u, 0x00051000u, 0x000f4100u},
    .AreaCode = 0xffu,
    .ConnectorDirection = 0u,
    .ProductName = "Visual Memory                 ",
    .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
    .StandbyPower = 100u,
    .MaxPower = 130u};

static const PacketDeviceInfo microphoneDeviceInfo = {
    .Func = FUNC_MICROPHONE,
    .FuncData = {0x0000000fu, 0u, 0u},
    .AreaCode = 0x03u,
    .ConnectorDirection = 0x01u,
    .ProductName = "SoundInputPeripheral (S.I.P.) ",
    .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
    .StandbyPower = 300u,
    .MaxPower = 300u};

static const PacketDeviceInfo rumbleDeviceInfo = {
    .Func = FUNC_VIBRATION,
    .FuncData = {0x01010000u, 0u, 0u},
    .AreaCode = 0xffu,
    .ConnectorDirection = 0u,
    .ProductName = "Puru Puru Pack                ",
    .ProductLicense = "Produced By or Under License From SEGA ENTERPRISES,LTD.     ",
    .StandbyPower = 200u,
    .MaxPower = 1600u};

static void buildPeripheralInfoPacket(uint slot, uint8_t peripheral)
{
  PeripheralInfoPacket[slot].Header.Command = CMD_RESPOND_DEVICE_STATUS;
  PeripheralInfoPacket[slot].Header.Destination = ADDRESS_DREAMCAST;
  PeripheralInfoPacket[slot].Header.Origin = 1u << slot;
  PeripheralInfoPacket[slot].Header.NumWords = sizeof(PeripheralInfoPacket[slot].Info) / 4u;

  if (peripheral == PERIPHERAL_VMU) {
    PeripheralInfoPacket[slot].Info = vmuDeviceInfo;
  } else if (peripheral == PERIPHERAL_MICROPHONE) {
    PeripheralInfoPacket[slot].Info = microphoneDeviceInfo;
  } else if (peripheral == PERIPHERAL_RUMBLE) {
    PeripheralInfoPacket[slot].Info = rumbleDeviceInfo;
  }

  mapleReplyEncodeInfoMetadata(&PeripheralInfoPacket[slot].Info, sizeof(PeripheralInfoPacket[slot].Info));
}

static void buildPeripheralAllInfoPacket(uint slot, uint8_t peripheral)
{
  PeripheralAllInfoPacket[slot].Header.Command = CMD_RESPOND_ALL_DEVICE_STATUS;
  PeripheralAllInfoPacket[slot].Header.Destination = ADDRESS_DREAMCAST;
  PeripheralAllInfoPacket[slot].Header.Origin = 1u << slot;
  PeripheralAllInfoPacket[slot].Header.NumWords =
      (sizeof(PacketDeviceInfo) +
       (peripheral == PERIPHERAL_MICROPHONE ? MIC_FREE_STATUS_BYTES : FREE_DEVICE_STATUS_BYTES)) /
      4u;

  if (peripheral == PERIPHERAL_VMU) {
    PeripheralAllInfoPacket[slot].Info = (PacketAllDeviceInfo){
        .Device = vmuDeviceInfo,
        .FreeDeviceStatus = "Version 1.005,1999/10/26,315-6208-05,SEGA Visual Memory System BIOS Produced by "};
  } else if (peripheral == PERIPHERAL_MICROPHONE) {
    // SIP section 2.7.7 text and padding, confirmed by the stock homebrew capture
    PeripheralAllInfoPacket[slot].Info = (PacketAllDeviceInfo){
        .Device = microphoneDeviceInfo,
        .FreeDeviceStatus = "Version 1.000,1998/05/22,315-6182       S4(SegaSoundSamplingSystem)/SamplingRate11.0257or8.085kHz/Bit14or8bit/NTSC only/Consumer Deveropment & Mamufacturing DIV.CSPD2-3    "};
  } else if (peripheral == PERIPHERAL_RUMBLE) {
    PeripheralAllInfoPacket[slot].Info = (PacketAllDeviceInfo){
        .Device = rumbleDeviceInfo,
        .FreeDeviceStatus = "Version 1.000,1998/11/10,315-6211-AH   ,Vibration Motor:1 , Fm:4 - 30Hz ,Pow:7  "};
  }

  mapleReplyEncodeInfoMetadata(&PeripheralAllInfoPacket[slot].Info, PeripheralAllInfoPacket[slot].Header.NumWords * 4u);
}

void mapleInitReplies(void)
{
  memset(replyHistories, 0, sizeof(replyHistories));

  for (uint slot = 0; slot < 2; slot++) {
    const uint8_t peripheral = slot == 0 ? flashData.sys.slot1PeriphType : flashData.sys.slot2PeriphType;

    if (peripheral != PERIPHERAL_NONE) {
      buildPeripheralInfoPacket(slot, peripheral);
      buildPeripheralAllInfoPacket(slot, peripheral);
    }
  }

  controllerInitReplies();
  vmuInitReplies();
  vmuLcdInitReplies();
  vmuTimerInitReplies();
  rumbleInitReplies();
  micInitReplies();
}

static bool dispatch(const MapleRequest *request, MapleReply *reply)
{
  const uint8_t destination = request->header.Destination & ADDRESS_PERIPHERAL_MASK;
  const uint8_t peripheral = configuredPeripheral(destination);

  if (destination != ADDRESS_CONTROLLER && peripheral == PERIPHERAL_NONE) {
    return false;
  }

  // retries reuse the last reply without running the peripheral command again
  if (request->header.Command == CMD_RESPOND_SEND_AGAIN) {
    if (request->dataLength != 0u || !mapleReplyReplay(replyHistory(destination), reply)) {
      mapleReplyError(reply, destination, CMD_RESPOND_UNKNOWN_COMMAND);
    }

    return true;
  }

  if (destination == ADDRESS_CONTROLLER) {
    return controllerExecuteRequest(request, reply);
  }

  // either slot can enumerate any peripheral
  const uint slot = destination == ADDRESS_SLOT2 ? 1u : 0u;

  if (request->header.Command == CMD_DEVICE_REQUEST || request->header.Command == CMD_ALL_STATUS_REQUEST) {
    if (peripheral == PERIPHERAL_RUMBLE && request->dataLength != 0u) {
      mapleReplyError(reply, destination, CMD_RESPOND_UNKNOWN_COMMAND);
      return true;
    }

    if (request->header.Command == CMD_DEVICE_REQUEST) {
      reply->frame = (uint8_t *)&PeripheralInfoPacket[slot];
      reply->length = sizeof(FInfoPacket);
    } else {
      reply->frame = (uint8_t *)&PeripheralAllInfoPacket[slot];
      reply->length = MAPLE_FRAME_BYTES(reply->frame[0]);
    }

    return true;
  }

  switch (peripheral) {
  case PERIPHERAL_VMU:
    if (request->dataLength >= 8u && request->function == FUNC_LCD && (request->header.Command == CMD_GET_MEDIA_INFO || request->header.Command == CMD_BLOCK_WRITE)) {
      return vmuLcdExecuteRequest(request, reply);
    }

    if (request->header.Command == CMD_RESET_DEVICE || request->header.Command == CMD_SHUTDOWN_DEVICE || request->function == FUNC_TIMER) {
      return vmuTimerExecuteRequest(request, reply);
    }

    return vmuExecuteRequest(request, reply);

  case PERIPHERAL_RUMBLE:
    return rumbleExecuteRequest(request, reply);

  case PERIPHERAL_MICROPHONE:
    return micExecuteRequest(request, reply);

  default:
    return false;
  }
}

static bool parseRequest(size_t size, MapleRequest *request)
{
  if (size < 5u || ((size - 1u) & 3u) != 0u) {
    return false;
  }

  memcpy(&request->header, requestFrame, sizeof(request->header));

  if (size != MAPLE_FRAME_BYTES(request->header.NumWords)) {
    return false;
  }

  request->data = requestFrame + sizeof(PacketHeader);
  request->dataLength = (size_t)request->header.NumWords * 4u;
  request->function = request->dataLength >= 4u ? mapleFrameReadLe32(request->data) : 0u;
  return true;
}

static MapleReplyHistory *replyHistory(uint8_t address)
{
  switch (address & ADDRESS_PERIPHERAL_MASK) {
  case ADDRESS_CONTROLLER:
    return &replyHistories[0];

  case ADDRESS_SLOT1:
    return &replyHistories[1];

  case ADDRESS_SLOT2:
    return &replyHistories[2];

  default:
    return NULL;
  }
}

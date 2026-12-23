#pragma once

#include <stddef.h>
#include <stdint.h>
#define MAPLE_FREE_DEVICE_STATUS_CAPACITY 256u

#define ADDRESS_DREAMCAST 0u
#define ADDRESS_CONTROLLER 0x20u
#define ADDRESS_PORT_MASK 0xc0u
#define ADDRESS_PERIPHERAL_MASK 0x3fu
#define ADDRESS_SLOT1 0x01u
#define ADDRESS_SLOT2 0x02u

// Free Device Status length in AllDeviceInfo for the controller, VMU and Puru Puru Pack
#define FREE_DEVICE_STATUS_BYTES 80u

enum MapleCommand {
  CMD_RESPOND_FILE_ERROR = -5,
  CMD_RESPOND_SEND_AGAIN = -4,
  CMD_RESPOND_UNKNOWN_COMMAND = -3,
  CMD_RESPOND_FUNC_CODE_UNSUPPORTED = -2,
  CMD_NO_RESPONSE = -1,
  CMD_DEVICE_REQUEST = 1,
  CMD_ALL_STATUS_REQUEST,
  CMD_RESET_DEVICE,
  CMD_SHUTDOWN_DEVICE,
  CMD_RESPOND_DEVICE_STATUS,
  CMD_RESPOND_ALL_DEVICE_STATUS,
  CMD_RESPOND_COMMAND_ACK,
  CMD_RESPOND_DATA_TRANSFER,
  CMD_GET_CONDITION,
  CMD_GET_MEDIA_INFO,
  CMD_BLOCK_READ,
  CMD_BLOCK_WRITE,
  CMD_BLOCK_COMPLETE,
  CMD_SET_CONDITION,
  CMD_FT4_CONTROL
};

enum MapleFunction {
  FUNC_CONTROLLER = 1,
  FUNC_MEMORY_CARD = 2,
  FUNC_LCD = 4,
  FUNC_TIMER = 8,
  FUNC_MICROPHONE = 16,
  FUNC_VIBRATION = 256
};

typedef struct PacketHeader {
  uint8_t NumWords;
  uint8_t Origin;
  uint8_t Destination;
  int8_t Command;
} PacketHeader;

typedef struct PacketDeviceInfo {
  // scalars are laid out for little-endian RP2040/RP2350 execution. The
  // mixed text/metadata words are reversed once when these replies are built
  uint32_t Func;
  uint32_t FuncData[3];
  uint8_t AreaCode;
  uint8_t ConnectorDirection;
  uint8_t ProductName[30];
  uint8_t ProductLicense[60];
  uint16_t StandbyPower;
  uint16_t MaxPower;
} PacketDeviceInfo;

typedef struct PacketAllDeviceInfo {
  PacketDeviceInfo Device;
  uint8_t FreeDeviceStatus[MAPLE_FREE_DEVICE_STATUS_CAPACITY];
} PacketAllDeviceInfo;

typedef struct FACKPacket {
  PacketHeader Header;
  uint8_t Checksum;
} FACKPacket;

typedef struct FInfoPacket {
  PacketHeader Header;
  PacketDeviceInfo Info;
  uint8_t Checksum;
} __attribute__((packed)) FInfoPacket;

typedef struct FAllInfoPacket {
  PacketHeader Header;
  PacketAllDeviceInfo Info;
  uint8_t Checksum;
} __attribute__((packed)) FAllInfoPacket;

_Static_assert(sizeof(PacketHeader) == 4u, "Maple wire header size");
_Static_assert(offsetof(PacketHeader, NumWords) == 0u && offsetof(PacketHeader, Origin) == 1u &&
                   offsetof(PacketHeader, Destination) == 2u &&
                   offsetof(PacketHeader, Command) == 3u,
               "Maple header field order");
_Static_assert(sizeof(PacketDeviceInfo) == 112u &&
                   sizeof(PacketAllDeviceInfo) == 112u + MAPLE_FREE_DEVICE_STATUS_CAPACITY,
               "Maple device info storage sizes");
_Static_assert(offsetof(PacketDeviceInfo, AreaCode) == 16u &&
                   offsetof(PacketDeviceInfo, ConnectorDirection) == 17u &&
                   offsetof(PacketDeviceInfo, ProductName) == 18u &&
                   offsetof(PacketDeviceInfo, ProductLicense) == 48u &&
                   offsetof(PacketDeviceInfo, StandbyPower) == 108u &&
                   offsetof(PacketDeviceInfo, MaxPower) == 110u &&
                   offsetof(PacketAllDeviceInfo, FreeDeviceStatus) == 112u,
               "Maple device info wire offsets");
_Static_assert(sizeof(FACKPacket) == 5u, "Maple wire ACK size");
_Static_assert(sizeof(FInfoPacket) == 117u, "Maple device info frame size");
_Static_assert(sizeof(FAllInfoPacket) == 117u + MAPLE_FREE_DEVICE_STATUS_CAPACITY,
               "Maple all-info storage capacity; wire length uses NumWords");
_Static_assert(offsetof(FAllInfoPacket, Info) == 4u &&
                   offsetof(FAllInfoPacket, Checksum) == 116u + MAPLE_FREE_DEVICE_STATUS_CAPACITY,
               "All-info payload and maximum-storage checksum offsets");

// a view into a validated, wire-order frame; payload is never word-cast
typedef struct MapleRequest {
  PacketHeader header;
  const uint8_t *data;
  size_t dataLength;
  uint32_t function;
} MapleRequest;

// every response points into fixed module-owned storage until TX completes
typedef struct MapleReply {
  uint8_t *frame;
  size_t length;
} MapleReply;

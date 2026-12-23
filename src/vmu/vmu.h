#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "maple/protocol.h"

#define VMU_STORAGE_BLOCK_BYTES 512u

typedef struct PacketMemoryInfo {
  uint32_t Func;
  uint16_t Reserved0;
  uint16_t TotalBlocks;
  uint16_t FATBlock;
  uint16_t RootBlock;
  uint16_t DirectoryBlock;
  uint16_t FATBlocks;
  uint16_t Reserved1;
  uint16_t DirectoryBlocks;
  uint16_t SaveBlocks;
  uint16_t SaveAreaBlock;
  uint32_t ExecutionFile;
} PacketMemoryInfo;

typedef struct PacketBlockRead {
  uint32_t Func;
  uint32_t Address;
  uint8_t Data[VMU_STORAGE_BLOCK_BYTES];
} PacketBlockRead;

typedef struct FMemoryInfoPacket {
  PacketHeader Header;
  PacketMemoryInfo Info;
  uint8_t Checksum;
} __attribute__((packed)) FMemoryInfoPacket;

typedef struct FBlockReadResponsePacket {
  PacketHeader Header;
  PacketBlockRead BlockRead;
  uint8_t Checksum;
} __attribute__((packed)) FBlockReadResponsePacket;

_Static_assert(sizeof(PacketMemoryInfo) == 28u, "PacketMemoryInfo wire size");
_Static_assert(sizeof(PacketBlockRead) == 520u, "PacketBlockRead wire size");
_Static_assert(sizeof(FMemoryInfoPacket) == 33u, "FMemoryInfoPacket wire size");
_Static_assert(sizeof(FBlockReadResponsePacket) == 525u, "FBlockReadResponsePacket wire size");

void vmuInitSharedState(void);
// core 0 before display/Maple startup; blocks while it writes flash. Converts 1.5 VMUs, formats blank
// pages and clears another program's leftovers, but halts on a damaged VMU rather than erase it
// true means the settings need a reset
bool vmuMigrateBeforeSplash(void);
// load the selected flash page into SRAM; formatting can mark sectors dirty
void vmuLoadAndCheckPage(void);

// menu-only flash read, after pending VMU writes have been flushed
// custom and built-in icons both read flash; call on core 0 with Maple parked
// prefer a custom mono icon, otherwise use the root's BIOS index; false for invalid pages
bool vmuReadMonoIcon(uint8_t page, uint8_t icon[128]);
void vmuApplyPendingPageChange(void);
void vmuFlushOneDirtySector(void);
void vmuActivatePageAfterFlush(void);
bool vmuHasDirtySectors(void);
void vmuAllowImmediateFlush(void);
void vmuPageButtonIrq(void);
void vmuRequestPageChange(int8_t direction);
bool vmuAdvanceHotswapPoll(void);
void vmuNoteControllerPoll(void);
void vmuInitReplies(void);
// core 1: true means a reply (including an error) was prepared in fixed storage
// the reply remains valid until the next Maple request
bool vmuExecuteRequest(const MapleRequest *request, MapleReply *reply);
void vmuFinishBlockReadTransmit(bool transmitted);

_Static_assert(offsetof(PacketMemoryInfo, TotalBlocks) == 6u, "PacketMemoryInfo.TotalBlocks wire offset");
_Static_assert(offsetof(PacketMemoryInfo, DirectoryBlocks) == 18u, "PacketMemoryInfo.DirectoryBlocks wire offset");
_Static_assert(offsetof(PacketMemoryInfo, ExecutionFile) == 24u, "PacketMemoryInfo.ExecutionFile wire offset");
_Static_assert(offsetof(FBlockReadResponsePacket, BlockRead) == 4u, "FBlockReadResponsePacket.BlockRead wire offset");
_Static_assert(offsetof(FBlockReadResponsePacket, Checksum) == 524u, "FBlockReadResponsePacket.Checksum wire offset");

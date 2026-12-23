#pragma once

#include "maple/protocol.h"
#include "settings.h"
#include <stdbool.h>

typedef struct PacketLCDInfo {
  uint32_t Func;
  uint8_t Unknown;
  uint8_t DisplayMode;
  uint8_t HeightMinus1;
  uint8_t WidthMinus1;
} PacketLCDInfo;

typedef struct FLCDInfoPacket {
  PacketHeader Header;
  PacketLCDInfo Info;
  uint8_t Checksum;
} __attribute__((packed)) FLCDInfoPacket;

_Static_assert(sizeof(PacketLCDInfo) == 8u, "PacketLCDInfo wire size");
_Static_assert(sizeof(FLCDInfoPacket) == 13u, "FLCDInfoPacket wire size");

// fixed start-to-start cadence, shared by the editor preview and core-0 LCD loop
#define VMU_ANIMATION_FRAME_US 16666u

// x/y are physical left-to-right, top-to-bottom coordinates within the lit image bounds
uint16_t vmuPaletteColor(const VmuPalette *palette, int x, int y, int width, int height, uint32_t timeMs);

void vmuLcdInitReplies(void);
// core 1: true means a reply (including an error) was prepared in fixed storage
// the reply remains valid until the next Maple request
bool vmuLcdExecuteRequest(const MapleRequest *request, MapleReply *reply);
void vmuLcdRenderPending(void);
void vmuLcdRequestRedraw(void);

// core 0 only; start after the splash/menu, update outside the menu even without LCD data
// draws/transmits only on a page or visibility change; never draws on SSD1331
void vmuLcdStartPageNumber(void);
void vmuLcdUpdatePageNumber(void);

// core 0 only; start after the splash/menu, cancel before entering the menu
void vmuLcdStartCalibrationWarning(bool enabled);
void vmuLcdUpdateCalibrationWarning(void);

_Static_assert(offsetof(PacketLCDInfo, Unknown) == 4u, "PacketLCDInfo.Unknown wire offset");
_Static_assert(offsetof(PacketLCDInfo, WidthMinus1) == 7u, "PacketLCDInfo.WidthMinus1 wire offset");

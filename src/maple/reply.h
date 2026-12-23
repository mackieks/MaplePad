#pragma once

#include "protocol.h"
#include <stdbool.h>

// convert readable device-info metadata to wire words once, after building the payload
void mapleReplyEncodeInfoMetadata(void *payload, size_t payloadSize);
void mapleReplyAck(MapleReply *reply, uint8_t origin);
void mapleReplyError(MapleReply *reply, uint8_t origin, int8_t command);

typedef struct MapleReplyHistory {
  MapleReply lastReply; // points to the peripheral's buffer, or to ackErrorCopy for a short reply
  FACKPacket ackErrorCopy;
} MapleReplyHistory;

// the application owns one history record per logical device
// core 1 records final prepared frames. Larger payloads must remain stable
// until that logical device's next reply; five-byte replies are copied here
void mapleReplyRemember(MapleReplyHistory *history, const MapleReply *reply);
bool mapleReplyReplay(const MapleReplyHistory *history, MapleReply *reply);

#include "reply.h"
#include <string.h>

static FACKPacket sharedPacket;

// call once after rebuilding a device-info payload, never on the transmit path
// Sega's text and mixed-width metadata reverse within each four-byte word
void mapleReplyEncodeInfoMetadata(void *payload, size_t payloadSize)
{
  uint8_t *bytes = payload;

  for (size_t i = 16u; i < payloadSize; i += 4u) {
    const uint8_t first = bytes[i];
    const uint8_t second = bytes[i + 1u];
    bytes[i] = bytes[i + 3u];
    bytes[i + 1u] = bytes[i + 2u];
    bytes[i + 2u] = second;
    bytes[i + 3u] = first;
  }
}

void mapleReplyAck(MapleReply *reply, uint8_t origin)
{
  sharedPacket.Header.Command = CMD_RESPOND_COMMAND_ACK;
  sharedPacket.Header.Destination = ADDRESS_DREAMCAST;
  sharedPacket.Header.Origin = origin;
  sharedPacket.Header.NumWords = 0u;
  reply->frame = (uint8_t *)&sharedPacket;
  reply->length = sizeof(sharedPacket);
}

void mapleReplyError(MapleReply *reply, uint8_t origin, int8_t command)
{
  sharedPacket.Header.Command = command;
  sharedPacket.Header.Destination = ADDRESS_DREAMCAST;
  sharedPacket.Header.Origin = origin;
  sharedPacket.Header.NumWords = 0u;
  reply->frame = (uint8_t *)&sharedPacket;
  reply->length = sizeof(sharedPacket);
}

void mapleReplyRemember(MapleReplyHistory *history, const MapleReply *reply)
{
  if (!history) {
    return;
  }

  history->lastReply = *reply;

  if (reply->length == sizeof(FACKPacket)) {
    memcpy(&history->ackErrorCopy, reply->frame, sizeof(history->ackErrorCopy));
    history->lastReply.frame = (uint8_t *)&history->ackErrorCopy;
  }
}

bool mapleReplyReplay(const MapleReplyHistory *history, MapleReply *reply)
{
  if (!history || !history->lastReply.length) {
    return false;
  }

  *reply = history->lastReply;
  return true;
}

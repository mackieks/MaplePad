#include "mic.h"
#include "i2s.h"
#include "inmp441.h"
#include "maple/maple_frame.h"
#include "maple/reply.h"
#include "hardware/sync.h"
#include <assert.h>
#include <string.h>

static uint16_t samples[MIC_SAMPLE_CAPACITY];
static uint16_t sampleHead;
static uint16_t sampleCount;
static bool sampling;
static bool lowRate;
static bool muLaw;
static bool overflow;
static bool captureEnabled;
static uint8_t gain;
static uint8_t expansion;
static FMicSamplesPacket SamplesPacket;
static FMicTestModePacket TestModePacket;
static FACKPacket ErrorPacket;

void micInitReplies(void)
{
  // the Maple loop assigns the selected slot address before transmission
  SamplesPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  SamplesPacket.Header.Destination = ADDRESS_DREAMCAST;
  SamplesPacket.Header.Origin = 0u;
  SamplesPacket.Samples.Func = FUNC_MICROPHONE;
  SamplesPacket.Samples.Reserved = 0u;
}

void micResetCapture(bool enabled)
{
  captureEnabled = enabled;
  sampling = false;
  lowRate = false;
  muLaw = false;
  gain = 0x0fu;
  expansion = 0u;
  sampleHead = 0u;
  sampleCount = 0u;
  overflow = false;

  if (enabled) {
    i2sStart(false);
  } else {
    i2sStop();
  }
}

void micPauseCapture(void)
{
  i2sStop();
  sampling = false;
  sampleCount = 0u;
  overflow = false;
}

void micStoreI2sSamples(const uint32_t *words, unsigned int count)
{
  if (!sampling) {
    return;
  }

  assert(count <= I2S_DMA_SAMPLES);
  uint16_t converted[I2S_DMA_SAMPLES];
  inmp441ConvertSamples(words, converted, count);
  micStoreSamples(converted, count);
}

void micStoreSamples(const uint16_t *input, unsigned int count)
{
  if (!sampling) {
    return;
  }

  uint16_t queued = sampleCount;
  uint16_t writeIndex = sampleHead + queued;

  if (writeIndex >= MIC_SAMPLE_CAPACITY) {
    writeIndex -= MIC_SAMPLE_CAPACITY;
  }

  for (unsigned int i = 0u; i < count; ++i) {
    if (queued == MIC_SAMPLE_CAPACITY) {
      // stock keeps exactly 240 samples until the next sample overruns them
      // discard that unread block and retain the newest remainder
      queued = 0u;
      overflow = true;
    }

    samples[writeIndex++] = input[i] & 0xfffcu;
    ++queued;

    if (writeIndex == MIC_SAMPLE_CAPACITY) {
      writeIndex = 0u;
    }
  }

  sampleCount = queued;
}

void micDiscardStagingAudio(void)
{
  if (!sampling) {
    return;
  }

  // a missed DMA staging block creates a gap before the newer audio. Do not
  // splice pre-gap queued audio into that remainder without reporting loss
  sampleHead = 0u;
  sampleCount = 0u;
  overflow = true;
}

static uint8_t micStatus(void)
{
  return (sampling ? 0x04u : 0u) | (lowRate ? 0x01u : 0u) | (muLaw ? 0x02u : 0u) |
         (expansion << 3u) | (overflow ? 0x40u : 0u);
}

static uint8_t micEncodeMuLaw(uint16_t sample)
{
  // G.711, fourteen-bit input: clipping 8159, bias 33, complemented code
  // canonical samples have zero low bits, so division is exact for both signs
  int32_t magnitude = (int16_t)sample / 4;
  const uint8_t mask = magnitude < 0 ? 0x7fu : 0xffu;

  if (magnitude < 0) {
    magnitude = -magnitude;
  }

  if (magnitude > 8159) {
    magnitude = 8159;
  }

  magnitude += 33;
  uint8_t segment = 0u;
  uint16_t end = 63u;

  while (magnitude > end) {
    end = (end << 1u) | 1u;
    ++segment;
  }

  if (segment == 8u) {
    return 0x7fu ^ mask;
  }

  const uint8_t code = (segment << 4u) | ((magnitude >> (segment + 1u)) & 0x0fu);
  return code ^ mask;
}

static void micErrorReply(MapleReply *reply, int8_t command)
{
  ErrorPacket.Header.Command = command;
  ErrorPacket.Header.Destination = ADDRESS_DREAMCAST;
  ErrorPacket.Header.Origin = 0u;
  ErrorPacket.Header.NumWords = 0u;
  reply->frame = (uint8_t *)&ErrorPacket;
  reply->length = sizeof(ErrorPacket);
}

bool micExecuteRequest(const MapleRequest *request, MapleReply *reply)
{
  const uint32_t interrupts = save_and_disable_interrupts();

  if (request->header.Command == CMD_RESET_DEVICE || request->header.Command == CMD_SHUTDOWN_DEVICE) {
    micResetCapture(captureEnabled);
    mapleReplyAck(reply, 0u);
  } else if (request->header.Command != CMD_FT4_CONTROL || request->dataLength != 8u) {
    micErrorReply(reply, CMD_RESPOND_UNKNOWN_COMMAND);
  } else if (request->function != FUNC_MICROPHONE) {
    micErrorReply(reply, CMD_RESPOND_FUNC_CODE_UNSUPPORTED);
  } else {
    const uint8_t parameter = request->data[6];

    switch (request->data[7]) {
    case 0x01u: { // Get_Sampling_Data
      if (parameter <= 0x1fu) {
        gain = parameter;
      }

      // include the partly filled DMA block, then take only complete Maple words
      i2sDrain();
      const uint16_t width = muLaw ? 1u : 2u;
      const uint16_t count = sampleCount & (muLaw ? ~3u : ~1u);
      const uint16_t roundedBytes = (count * width + 15u) & ~15u;
      SamplesPacket.Header.NumWords = 2u + count * width / 4u;
      SamplesPacket.Samples.SampleCount = count;
      SamplesPacket.Samples.Gain = gain;
      SamplesPacket.Samples.Status = micStatus();
      overflow = false;

      // stock physical blocks are 16 bytes: eight PCM or sixteen mu-law samples
      // padding is not consumed audio and is excluded from SampleCount
      memset(SamplesPacket.Data, 0, roundedBytes);
      uint16_t readIndex = sampleHead;

      if (muLaw) {
        // reverse each quartet so host memory receives chronological codes
        for (uint16_t i = 0u; i < count; ++i) {
          SamplesPacket.Data[i ^ 3u] = micEncodeMuLaw(samples[readIndex++]);

          if (readIndex == MIC_SAMPLE_CAPACITY) {
            readIndex = 0u;
          }
        }
      } else {
        for (uint16_t i = 0u; i < count; i += 2u) {
          uint16_t first = samples[readIndex++];

          if (readIndex == MIC_SAMPLE_CAPACITY) {
            readIndex = 0u;
          }

          uint16_t second = samples[readIndex++];

          if (readIndex == MIC_SAMPLE_CAPACITY) {
            readIndex = 0u;
          }

          if (expansion == 1u) {
            first |= (first >> 2u) & 3u;
            second |= (second >> 2u) & 3u;
          } else if (expansion == 2u) {
            first |= 2u;
            second |= 2u;
          }

          SamplesPacket.Data[i * 2u] = second >> 8u;
          SamplesPacket.Data[i * 2u + 1u] = second;
          SamplesPacket.Data[i * 2u + 2u] = first >> 8u;
          SamplesPacket.Data[i * 2u + 3u] = first;
        }
      }

      // leave any incomplete pair or quartet queued for the next read
      sampleHead = readIndex;
      sampleCount -= count;
      reply->frame = (uint8_t *)&SamplesPacket;
      reply->length = 13u + roundedBytes;
      break;
    }

    case 0x02u: { // Basic_Control
      const bool start = (parameter & 0x80u) != 0u;

      if (sampling && start) {
        // the ASIC rejects even an unchanged repeated start. Audio continues
        micErrorReply(reply, CMD_RESPOND_UNKNOWN_COMMAND);
        break;
      }

      const uint8_t type = parameter & 3u;
      const bool newType = type < 2u ? type == 1u : muLaw;
      const uint8_t frequency = (parameter >> 2u) & 3u;
      const bool newRate = frequency < 2u ? frequency == 1u : lowRate;

      // discard completed old-session samples before enabling the new one
      sampling = false;
      i2sDrain();
      sampleHead = 0u;
      sampleCount = 0u;
      overflow = false;

      if (newRate != lowRate && captureEnabled) {
        i2sStart(newRate);
      }

      lowRate = newRate;
      muLaw = newType;
      sampling = start;
      mapleReplyAck(reply, 0u);
      break;
    }

    case 0x03u: // AMP_Control
      if (parameter <= 0x1fu) {
        gain = parameter;
        mapleReplyAck(reply, 0u);
      } else {
        micErrorReply(reply, CMD_RESPOND_UNKNOWN_COMMAND);
      }

      break;

    case 0x04u: // EXTU
      if (!sampling && parameter <= 2u) {
        expansion = parameter;
        mapleReplyAck(reply, 0u);
      } else {
        micErrorReply(reply, CMD_RESPOND_UNKNOWN_COMMAND);
      }

      break;

    case 0xfcu: { // Test_Mode
      TestModePacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
      TestModePacket.Header.Destination = ADDRESS_DREAMCAST;
      TestModePacket.Header.Origin = 0u;
      TestModePacket.Header.NumWords = 5u;

      TestModePacket.Samples.Func = FUNC_MICROPHONE;
      TestModePacket.Samples.SampleCount = 0u;
      TestModePacket.Samples.Reserved = 0u;
      TestModePacket.Samples.Gain = gain;
      TestModePacket.Samples.Status = micStatus();

      // use the captured stopped/running values for registers our digital mic does not have
      TestModePacket.Diagnostic.CREG0 = 0x40u;
      TestModePacket.Diagnostic.CREG1 = 0x40u;
      TestModePacket.Diagnostic.CREG2 = 0u;
      TestModePacket.Diagnostic.SCREG = (sampling ? 0x04u : 0u) | (lowRate ? 0x01u : 0u);
      TestModePacket.Diagnostic.ADCREG0 = sampling ? 0x0fu : 0x01u;
      TestModePacket.Diagnostic.ADCREG1 = sampling ? 0x01u : 0x0fu;
      TestModePacket.Diagnostic.SDSREG = 0u;
      TestModePacket.Diagnostic.LREG = sampling ? 0x03u : 0x02u;
      TestModePacket.Diagnostic.ReceiveCommand = sampling ? 0x0fu : 0x01u;
      TestModePacket.Diagnostic.ErrorPoint = 0xfcu;

      // SIP labels this byte 00H; captured templates contain 01H or 0AH
      TestModePacket.Diagnostic.Reserved = sampling ? 0x01u : 0x0au;
      TestModePacket.Diagnostic.ErrorYesNo = 0xaau;

      uint8_t *diagnostic = (uint8_t *)&TestModePacket.Diagnostic;

      for (size_t i = 0u; i < sizeof(PacketMicDiagnostic); i += 4u) {
        const uint8_t first = diagnostic[i], second = diagnostic[i + 1u];
        diagnostic[i] = diagnostic[i + 3u];
        diagnostic[i + 1u] = diagnostic[i + 2u];
        diagnostic[i + 2u] = second;
        diagnostic[i + 3u] = first;
      }

      // this read-only reply neither consumes audio nor clears SBFOV
      reply->frame = (uint8_t *)&TestModePacket;
      reply->length = sizeof(TestModePacket);
      break;
    }

    default:
      micErrorReply(reply, CMD_RESPOND_UNKNOWN_COMMAND);
      break;
    }
  }

  restore_interrupts(interrupts);
  return true;
}

bool micSampleReplyValid(const MapleRequest *request, const MapleReply *reply)
{
  // the Maple loop verifies slot ownership before accepting a microphone sample reply
  if (request->header.Command != CMD_FT4_CONTROL || request->dataLength != 8u || request->function != FUNC_MICROPHONE || request->data[7] != 1u || reply->length < 13u || reply->frame[3] != CMD_RESPOND_DATA_TRANSFER || mapleFrameReadLe32(reply->frame + 4u) != FUNC_MICROPHONE) {
    return false;
  }

  const uint8_t count = reply->frame[8];
  const bool compressed = (reply->frame[11] & 0x02u) != 0u;
  const uint16_t width = compressed ? 1u : 2u;
  return count <= MIC_SAMPLE_CAPACITY && (count & (compressed ? 3u : 1u)) == 0u &&
         reply->frame[0] == 2u + count * width / 4u &&
         reply->length == 13u + ((count * width + 15u) & ~15u);
}

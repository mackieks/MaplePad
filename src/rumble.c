#include "rumble.h"
#include "board.h"
#include "settings.h"
#include "maple/maple_frame.h"
#include "maple/reply.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"
#include <string.h>

#define RUMBLE_DEFAULT_AST 0x13u
#define RUMBLE_AST_UNIT_US 250000u
// F=(Freq+1)/2 Hz, so a full pulse takes 2,000,000 of these phase units
#define RUMBLE_PERIOD_UNITS 2000000u

// keep accepted settings on core 1 so the DC can read them after the motor stops
static FPuruPuruInfoPacket PuruPuruInfoPacket;
static FPuruPuruConditionPacket PuruPuruConditionPacket;
static FPuruPuruBlockReadResponsePacket PuruPuruDataPacket;
static uint8_t currentAST = RUMBLE_DEFAULT_AST;
static spin_lock_t *sharedStateLock;

typedef struct RumbleCommand {
  PacketPuruPuruCondition condition;
  uint8_t AST;
  uint64_t startedAtUs;
} RumbleCommand;

// core 1 hands new commands to core 0 through this pending record
static RumbleCommand pendingCommand;
static bool commandPending;

// only core 0's timer and menu code touch the running command
static RumbleCommand currentCommand;
static bool rumbleRunning;
static uint16_t motorLevel;

static void rumbleQueueMotorCommand(void);
static void rumbleResetProtocolDefaults(void);

// claim the short publication lock before starting either core
void rumbleInitSharedState(void)
{
  sharedStateLock = spin_lock_instance(spin_lock_claim_unused(true));
}

// run the motor on core 0, checking in every 500 us
bool rumbleUpdateMotorTimer(struct repeating_timer *timer)
{
  (void)timer;

  // pick up the latest vibe command, then let go of the lock to work out the pulse
  const uint32_t interrupts = spin_lock_blocking(sharedStateLock);

  if (commandPending) {
    currentCommand = pendingCommand;
    commandPending = false;
    rumbleRunning = true;
  }

  spin_unlock(sharedStateLock, interrupts);

  uint16_t level = 0u;

  if (rumbleRunning) {
    // we have no H-bridge, so either direction runs the motor the same way
    const PacketPuruPuruCondition command = currentCommand.condition;
    const uint8_t Ppow = (command.POW >> 4u) & 7u;
    const uint8_t Mpow = command.POW & 7u;
    const uint8_t magnitude = Ppow ? Ppow : Mpow;
    const bool CNT = (command.CTRL & 1u) != 0u;

    // first, stop if POW is zero or CNT mode has run out of time
    const uint64_t elapsed = to_us_since_boot(get_absolute_time()) - currentCommand.startedAtUs;
    const uint64_t autoStopDuration =
        ((uint64_t)currentCommand.AST + 1u) * RUMBLE_AST_UNIT_US;

    if (!magnitude || (CNT && elapsed >= autoStopDuration)) {
      rumbleRunning = false;
    } else {
      // use elapsed time so a late timer callback doesn't stretch the pulse
      const uint64_t phase = elapsed * ((uint64_t)command.Freq + 1u);
      const uint64_t periods = phase / RUMBLE_PERIOD_UNITS;

      // Inc=0 still means one pulse when we're not ramping
      const uint8_t cyclesPerStep = command.Inc ? command.Inc : 1u;
      const bool INH = (command.POW & 0x80u) != 0u; // convergent vibration
      const bool EXH = (command.POW & 0x08u) != 0u; // divergent vibration
      uint8_t steps = 1u;

      if (INH) {
        steps = magnitude;
      } else if (EXH) {
        steps = 8u - magnitude;
      }

      // finish after one pattern, or loop back to its starting strength
      uint64_t step = periods / cyclesPerStep;

      if (!CNT && step >= steps) {
        rumbleRunning = false;
      } else {
        step %= steps;

        uint8_t strength = magnitude;

        if (INH) {
          strength = magnitude - step;
        } else if (EXH) {
          strength = magnitude + step;
        }

        // run the motor for the first half of each pulse at the requested strength
        if (phase % RUMBLE_PERIOD_UNITS < RUMBLE_PERIOD_UNITS / 2u) {
          level = 0x9fffu + (uint32_t)(strength - 1u) * (0xffffu - 0x9fffu) / 6u;
        }
      }
    }
  }

  // keep the accepted command for readback even after the motor stops
  if (level != motorLevel) {
    pwm_set_gpio_level(BOARD_RUMBLE, level);
    motorLevel = level;
  }

  return flashData.sys.slot1PeriphType == PERIPHERAL_RUMBLE || flashData.sys.slot2PeriphType == PERIPHERAL_RUMBLE;
}

bool rumbleExecuteRequest(const MapleRequest *request, MapleReply *reply)
{
  size_t expectedLength;

  switch (request->header.Command) {
  case CMD_RESET_DEVICE:
  case CMD_SHUTDOWN_DEVICE:
    expectedLength = 0u;
    break;

  case CMD_GET_CONDITION:
    expectedLength = 4u;
    break;

  case CMD_GET_MEDIA_INFO:
  case CMD_BLOCK_READ:
  case CMD_SET_CONDITION:
    expectedLength = 8u;
    break;

  case CMD_BLOCK_WRITE:
    expectedLength = 12u;
    break;

  default:
    mapleReplyError(reply, 0u, CMD_RESPOND_UNKNOWN_COMMAND);
    return true;
  }

  if (request->dataLength != expectedLength) {
    mapleReplyError(reply, 0u, CMD_RESPOND_UNKNOWN_COMMAND);
    return true;
  }

  if (expectedLength && request->function != FUNC_VIBRATION) {
    mapleReplyError(reply, 0u, CMD_RESPOND_FUNC_CODE_UNSUPPORTED);
    return true;
  }

  const uint8_t *data = request->data;

  switch (request->header.Command) {
  case CMD_RESET_DEVICE:
  case CMD_SHUTDOWN_DEVICE:
    rumbleResetProtocolDefaults();
    rumbleQueueMotorCommand();
    break;

  case CMD_GET_CONDITION:
    reply->frame = (uint8_t *)&PuruPuruConditionPacket;
    reply->length = sizeof(PuruPuruConditionPacket);
    return true;

  case CMD_GET_MEDIA_INFO:
    // VN comes first on the DC, so it goes last in this Maple word
    if (mapleFrameReadLe32(data + 4u) != 0x01000000u) {
      break;
    }

    reply->frame = (uint8_t *)&PuruPuruInfoPacket;
    reply->length = sizeof(PuruPuruInfoPacket);
    return true;

  case CMD_SET_CONDITION: {
    const uint8_t inc = data[4];
    const uint8_t freq = data[5];
    const uint8_t POW = data[6];
    const uint8_t CTRL = data[7];
    const uint8_t Ppow = (POW >> 4u) & 7u;
    const uint8_t Mpow = POW & 7u;

    // FT8 CTRL: VN in bits 7..4, reserved in 3..1, CNT in bit 0
    // FT8 POW: INH, Ppow, EXH, Mpow; only one direction and ramp at a time
    const uint8_t VN = CTRL >> 4u;
    const bool reserved = (CTRL & 0x0eu) != 0u;
    const bool INH = (POW & 0x80u) != 0u;
    const bool EXH = (POW & 0x08u) != 0u;

    if (VN != 1u || reserved || (Ppow && Mpow) || (INH && EXH)) {
      break;
    }

    const bool stopped = !Ppow && !Mpow;

    if (!stopped && (freq < 0x07u || freq > 0x3bu || ((INH || EXH) && !inc))) {
      break;
    }

    // match the stock stop values, then start fresh even if the command is unchanged
    PuruPuruConditionPacket.Condition.CTRL = stopped ? 0x10u : CTRL;
    PuruPuruConditionPacket.Condition.POW = stopped ? 0u : POW;
    PuruPuruConditionPacket.Condition.Freq = stopped ? 0x07u : freq;
    PuruPuruConditionPacket.Condition.Inc = inc;
    rumbleQueueMotorCommand();
    mapleReplyAck(reply, 0u);
    return true;
  }

  case CMD_BLOCK_READ:
    if (mapleFrameReadLe32(data + 4u) != 0u) {
      break;
    }

    reply->frame = (uint8_t *)&PuruPuruDataPacket;
    reply->length = sizeof(PuruPuruDataPacket);
    return true;

  case CMD_BLOCK_WRITE: {
    if (mapleFrameReadLe32(data + 4u) != 0u) {
      break;
    }

    const uint16_t ASR = (uint16_t)data[10] | ((uint16_t)data[11] << 8u);

    if (ASR != 0u && ASR != 2u) {
      break;
    }

    // keep this block for readback, but only ASR=2 changes the auto-stop time
    PuruPuruDataPacket.PuruPuruBlockRead.Data.Padding = data[8];
    PuruPuruDataPacket.PuruPuruBlockRead.Data.AST = data[9];
    PuruPuruDataPacket.PuruPuruBlockRead.Data.ASR = ASR;

    if (ASR == 2u) {
      currentAST = data[9];
    }

    mapleReplyAck(reply, 0u);
    return true;
  }

  default:
    break;
  }

  if (request->header.Command == CMD_RESET_DEVICE || request->header.Command == CMD_SHUTDOWN_DEVICE) {
    mapleReplyAck(reply, 0u);
  } else {
    mapleReplyError(reply, 0u, CMD_RESPOND_UNKNOWN_COMMAND);
  }

  return true;
}

void rumbleClearCommandsForMenu(void)
{
  // the menu calls this on core 0 with the timer stopped and core 1 parked
  rumbleResetProtocolDefaults();
  memset(&currentCommand, 0, sizeof(currentCommand));
  rumbleRunning = false;
  motorLevel = 0u;

  const uint32_t interrupts = spin_lock_blocking(sharedStateLock);
  commandPending = false;
  spin_unlock(sharedStateLock, interrupts);
}

// set up the replies the DC will read
void rumbleInitReplies(void)
{
  // the Maple loop assigns the selected slot address before transmission
  PuruPuruInfoPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  PuruPuruInfoPacket.Header.Destination = ADDRESS_DREAMCAST;
  PuruPuruInfoPacket.Header.Origin = 0u;
  PuruPuruInfoPacket.Header.NumWords = sizeof(PuruPuruInfoPacket.Info) / 4u;
  PuruPuruInfoPacket.Info.Func = FUNC_VIBRATION;
  PuruPuruInfoPacket.Info.VSet0 = 0x10u;
  PuruPuruInfoPacket.Info.VSet1 = 0xe0u;
  PuruPuruInfoPacket.Info.FMin = 0x07u;
  PuruPuruInfoPacket.Info.FMax = 0x3bu;

  PuruPuruConditionPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  PuruPuruConditionPacket.Header.Destination = ADDRESS_DREAMCAST;
  PuruPuruConditionPacket.Header.Origin = 0u;
  PuruPuruConditionPacket.Header.NumWords = sizeof(PuruPuruConditionPacket.Condition) / 4u;
  PuruPuruConditionPacket.Condition.Func = FUNC_VIBRATION;

  PuruPuruDataPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  PuruPuruDataPacket.Header.Destination = ADDRESS_DREAMCAST;
  PuruPuruDataPacket.Header.Origin = 0u;
  PuruPuruDataPacket.Header.NumWords = sizeof(PuruPuruDataPacket.PuruPuruBlockRead) / 4u;
  PuruPuruDataPacket.PuruPuruBlockRead.Func = FUNC_VIBRATION;
  PuruPuruDataPacket.PuruPuruBlockRead.Address = 0u;

  rumbleResetProtocolDefaults();
}

static void rumbleQueueMotorCommand(void)
{
  const RumbleCommand command = {.condition = PuruPuruConditionPacket.Condition,
                                 .AST = currentAST,
                                 .startedAtUs = to_us_since_boot(get_absolute_time())};

  const uint32_t interrupts = spin_lock_blocking(sharedStateLock);
  pendingCommand = command;
  commandPending = true;
  spin_unlock(sharedStateLock, interrupts);
}

// reset accepted FT8 fields; motor commands are queued separately
static void rumbleResetProtocolDefaults(void)
{
  PuruPuruConditionPacket.Condition.CTRL = 0u;
  PuruPuruConditionPacket.Condition.POW = 0u;
  PuruPuruConditionPacket.Condition.Freq = 0u;
  PuruPuruConditionPacket.Condition.Inc = 0u;

  currentAST = RUMBLE_DEFAULT_AST;
  PuruPuruDataPacket.PuruPuruBlockRead.Data.Padding = 0u;
  PuruPuruDataPacket.PuruPuruBlockRead.Data.AST = RUMBLE_DEFAULT_AST;
  PuruPuruDataPacket.PuruPuruBlockRead.Data.ASR = 0u;
}

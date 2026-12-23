#include "vmu_timer.h"
#include "board.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "maple/maple_frame.h"
#include "maple/reply.h"
#include "pico/rand.h"
#include "pico/stdlib.h"
#include "settings.h"

#define RTC_POLL_US 100000u
#define STARTUP_BEEP_US 1000000u
#define STARTUP_BEEP_PERIOD_US 358u  // F7, approximately 2794 Hz at the 1 MHz PWM timebase
#define STARTUP_BEEP_RANDOM_ODDS 10u // random mode beeps on one power-up in this many

static spin_lock_t *timerLock;
static RtcDateTime currentTime = {.year = 1999u, .month = 9u, .day = 9u, .hour = 9u, .minute = 9u, .second = 9u};
static uint32_t timeGeneration;
static bool timePending;
bool rtcPresent;
static uint32_t lastRtcPollUs;
static uint8_t buzzerPeriod;
static uint8_t buzzerLow;
static bool buzzerPending;
static bool startupBeepRunning; // core 0 only
static uint32_t startupBeepStart;
static FTimerConditionPacket TimerConditionPacket;
static FTimerBlockReadResponsePacket TimerDataPacket;

static bool validDate(const RtcDateTime *date);

void vmuTimerInit(void)
{
  timerLock = spin_lock_instance(spin_lock_claim_unused(true));
  rtcPresent = rv3028Init();
  if (rtcPresent) {
    rv3028Read(&currentTime);
  }

  lastRtcPollUs = time_us_32() - RTC_POLL_US;
}

bool vmuTimerExecuteRequest(const MapleRequest *request, MapleReply *reply)
{
  RtcDateTime date;
  uint32_t interrupts;
  const uint8_t *data = request->data;

  // malformed FT3 commands get a retry response without touching shared state
  mapleReplyError(reply, 0u, CMD_RESPOND_SEND_AGAIN);

  switch (request->header.Command) {
  case CMD_RESET_DEVICE:
  case CMD_SHUTDOWN_DEVICE:
    if (request->dataLength != 0u) {
      return true;
    }

    interrupts = spin_lock_blocking(timerLock);
    buzzerPeriod = 0u;
    buzzerLow = 0u;
    buzzerPending = true;
    spin_unlock(timerLock, interrupts);
    mapleReplyAck(reply, 0u);
    return true;

  case CMD_BLOCK_READ:
    if (request->dataLength != 8u || mapleFrameReadLe32(data + 4u) != 0u) {
      return true;
    }

    vmuTimerReadSnapshot(&date);
    TimerDataPacket.TimerBlockRead.YearHigh = date.year >> 8;
    TimerDataPacket.TimerBlockRead.YearLow = date.year & 0xffu;
    TimerDataPacket.TimerBlockRead.Month = date.month;
    TimerDataPacket.TimerBlockRead.Day = date.day;
    TimerDataPacket.TimerBlockRead.Hour = date.hour;
    TimerDataPacket.TimerBlockRead.Minute = date.minute;
    TimerDataPacket.TimerBlockRead.Second = date.second;
    TimerDataPacket.TimerBlockRead.DayOfWeek = 0u;
    reply->frame = (uint8_t *)&TimerDataPacket;
    reply->length = sizeof(TimerDataPacket);
    return true;

  case CMD_BLOCK_WRITE:
    if (request->dataLength != 16u || mapleFrameReadLe32(data + 4u) != 0u) {
      return true;
    }

    // SH-4 stores the year little-endian, then sends each Maple word MSB first
    date.year = (uint16_t)data[10] << 8 | data[11];
    date.month = data[9];
    date.day = data[8];
    date.hour = data[15];
    date.minute = data[14];
    date.second = data[13];
    date.weekday = 0u; // stock VMU does not advertise weekday writes
    if (!vmuTimerQueueTimeWrite(&date)) {
      return true;
    }

    mapleReplyAck(reply, 0u);
    return true;

  case CMD_GET_CONDITION:
    if (request->dataLength != 4u) {
      return true;
    }

    reply->frame = (uint8_t *)&TimerConditionPacket;
    reply->length = sizeof(TimerConditionPacket);
    return true;

  case CMD_SET_CONDITION:
    if (request->dataLength != 8u || (data[7] && data[6] > data[7])) {
      return true;
    }

    // waveform 1 is in the low half of the host word; waveform 2 is ignored
    interrupts = spin_lock_blocking(timerLock);
    buzzerPeriod = flashData.sys.beepEnable ? data[7] : 0u;
    buzzerLow = flashData.sys.beepEnable ? data[6] : 0u;
    buzzerPending = true;
    spin_unlock(timerLock, interrupts);
    mapleReplyAck(reply, 0u);
    return true;

  default:
    mapleReplyError(reply, 0u, CMD_RESPOND_UNKNOWN_COMMAND);
    return true;
  }
}

void vmuTimerApplyPendingBuzzer(void)
{
  // take only a short snapshot; I2C and PWM changes happen after releasing the lock
  uint32_t interrupts = spin_lock_blocking(timerLock);
  const bool noVmu = flashData.sys.slot1PeriphType != PERIPHERAL_VMU && flashData.sys.slot2PeriphType != PERIPHERAL_VMU;
  if ((!flashData.sys.beepEnable || noVmu) && (buzzerPeriod || buzzerLow || startupBeepRunning)) {
    buzzerPeriod = 0u;
    buzzerLow = 0u;
    buzzerPending = true;
  }

  bool soundPending = buzzerPending;
  const uint8_t period = buzzerPeriod;
  const uint8_t low = buzzerLow;
  buzzerPending = false;
  spin_unlock(timerLock, interrupts);

  // a host command takes over immediately; otherwise stop the startup note after 1s
  if (soundPending) {
    startupBeepRunning = false;
  } else if (startupBeepRunning && (uint32_t)(time_us_32() - startupBeepStart) >= STARTUP_BEEP_US) {
    startupBeepRunning = false;
    soundPending = true;
  }

#ifdef BOARD_BUZZER
  if (soundPending) {
    const uint slice = pwm_gpio_to_slice_num(BOARD_BUZZER);
    const uint channel = pwm_gpio_to_channel(BOARD_BUZZER);
    pwm_set_enabled(slice, false);
    pwm_set_counter(slice, 0u);
    pwm_set_chan_level(slice, channel, 0u);

    if (period && low && low < period) {
      pwm_set_wrap(slice, period - 1u);
      pwm_set_chan_level(slice, channel, period - low);
      pwm_set_enabled(slice, true);
    }
  }
#endif
}

void vmuTimerStartupBeep(void)
{
  if (!flashData.sys.beepEnable || !flashData.sys.startupBeep) {
    return;
  }

  if (flashData.sys.slot1PeriphType != PERIPHERAL_VMU && flashData.sys.slot2PeriphType != PERIPHERAL_VMU) {
    return;
  }

  if (flashData.sys.startupBeepMode == STARTUP_BEEP_RANDOM && get_rand_32() % STARTUP_BEEP_RANDOM_ODDS != 0u) {
    return;
  }

#ifdef BOARD_BUZZER
  // F7 needs a longer period than FT3's eight-bit host waveform field can hold
  const uint slice = pwm_gpio_to_slice_num(BOARD_BUZZER);
  const uint channel = pwm_gpio_to_channel(BOARD_BUZZER);
  pwm_set_enabled(slice, false);
  pwm_set_counter(slice, 0u);
  pwm_set_wrap(slice, STARTUP_BEEP_PERIOD_US - 1u);
  pwm_set_chan_level(slice, channel, STARTUP_BEEP_PERIOD_US / 2u);
  pwm_set_enabled(slice, true);

  startupBeepStart = time_us_32();
  startupBeepRunning = true;
#endif
}

void vmuTimerPollRtc(void)
{
  const uint32_t now = time_us_32();
  if (!rtcPresent || now - lastRtcPollUs < RTC_POLL_US) {
    return;
  }

  lastRtcPollUs = now;

  // a host write takes priority; do not let an older read replace a newer write
  uint32_t interrupts = spin_lock_blocking(timerLock);
  const uint32_t generation = timeGeneration;
  const bool writePending = timePending;
  RtcDateTime date = currentTime;
  spin_unlock(timerLock, interrupts);

  bool success;
  if (writePending) {
    success = rv3028Write(&date);
  } else {
    success = rv3028Read(&date);
  }
  if (!success) {
    return;
  }

  interrupts = spin_lock_blocking(timerLock);
  if (generation == timeGeneration) {
    if (writePending) {
      timePending = false;
    } else {
      currentTime = date;
    }
  }
  spin_unlock(timerLock, interrupts);
}

void vmuTimerRefreshRtc(void)
{
  lastRtcPollUs = time_us_32() - RTC_POLL_US;
  vmuTimerPollRtc();
}

void vmuTimerStopBuzzer(void)
{
  // core 0 applies a stop now; core 1 must be parked during menu transitions
  const uint32_t interrupts = spin_lock_blocking(timerLock);
  buzzerPeriod = 0u;
  buzzerLow = 0u;
  buzzerPending = true;
  spin_unlock(timerLock, interrupts);

  vmuTimerApplyPendingBuzzer();
}

void vmuTimerReadSnapshot(RtcDateTime *date)
{
  const uint32_t interrupts = spin_lock_blocking(timerLock);
  *date = currentTime;
  spin_unlock(timerLock, interrupts);
}

bool vmuTimerQueueTimeWrite(const RtcDateTime *date)
{
  if (!validDate(date)) {
    return false;
  }

  const uint32_t interrupts = spin_lock_blocking(timerLock);
  currentTime = *date;
  timeGeneration++;
  timePending = rtcPresent;
  spin_unlock(timerLock, interrupts);
  return true;
}

void vmuTimerInitReplies(void)
{
  // the Maple loop assigns the selected slot address before transmission
  TimerConditionPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  TimerConditionPacket.Header.Destination = ADDRESS_DREAMCAST;
  TimerConditionPacket.Header.Origin = 0u;
  TimerConditionPacket.Header.NumWords = sizeof(TimerConditionPacket.Condition) / 4u;

  TimerConditionPacket.Condition.Func = FUNC_TIMER;
  TimerConditionPacket.Condition.Reserved0 = 0u;
  TimerConditionPacket.Condition.Reserved1 = 0u;
  TimerConditionPacket.Condition.Reserved2 = 0u;
  TimerConditionPacket.Condition.BT = 0xffu;

  TimerDataPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  TimerDataPacket.Header.Destination = ADDRESS_DREAMCAST;
  TimerDataPacket.Header.Origin = 0u;
  TimerDataPacket.Header.NumWords = sizeof(TimerDataPacket.TimerBlockRead) / 4u;

  TimerDataPacket.TimerBlockRead.Func = FUNC_TIMER;
  TimerDataPacket.TimerBlockRead.YearHigh = 0x07u;
  TimerDataPacket.TimerBlockRead.YearLow = 0xcfu; // 1999
  TimerDataPacket.TimerBlockRead.Month = 0x09u;
  TimerDataPacket.TimerBlockRead.Day = 0x09u;
  TimerDataPacket.TimerBlockRead.Hour = 0x09u;
  TimerDataPacket.TimerBlockRead.Minute = 0x09u;
  TimerDataPacket.TimerBlockRead.Second = 0x09u;
  TimerDataPacket.TimerBlockRead.DayOfWeek = 0x00u;
}

static bool validDate(const RtcDateTime *date)
{
  static const uint8_t monthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool invalidCalendar = date->year < 1998u || date->year > 2097u || date->month < 1u || date->month > 12u;
  const bool invalidTime = date->hour > 23u || date->minute > 59u || date->second > 59u;

  if (invalidCalendar || invalidTime) {
    return false;
  }

  uint days = monthDays[date->month - 1u];
  if (date->month == 2u && date->year % 4u == 0u) {
    days++;
  }

  return date->day >= 1u && date->day <= days;
}

#include "rv3028.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"

#define RTC_I2C_TIMEOUT_US 2000u
#define RTC_EEPROM_TIMEOUT_MS 100u
#define RTC_STATUS 0x0eu
#define RTC_CONTROL1 0x0fu
#define RTC_CONTROL2 0x10u
#define RTC_EE_ADDRESS 0x25u
#define RTC_EE_DATA 0x26u
#define RTC_EE_COMMAND 0x27u
#define RTC_BACKUP 0x37u
#define RTC_EE_BUSY 0x80u
#define RTC_EE_REFRESH_DISABLE 0x08u
#define RTC_HOUR_12 0x02u
#define RTC_BACKUP_MODE 0x0cu
#define RTC_BACKUP_DIRECT 0x04u
#define RTC_CHARGE_ENABLE 0x20u
#define RTC_FAST_EDGE 0x10u

static bool readRegisters(uint8_t reg, uint8_t *data, size_t length);
static bool writeRegister(uint8_t reg, uint8_t value);
static bool waitEeprom(void);
static bool readBackupEeprom(uint8_t *backup);
static uint8_t fromBcd(uint8_t value);
static uint8_t toBcd(uint8_t value);

bool rv3028Init(void)
{
  uint8_t control1, control2;
  if (!readRegisters(RTC_CONTROL1, &control1, 1u)) {
    return false;
  }

  if (!readRegisters(RTC_CONTROL2, &control2, 1u)) {
    return false;
  }

  // an RTC previously used in 12-hour mode must retain the same hour
  if (control2 & RTC_HOUR_12) {
    uint8_t hour;
    if (!readRegisters(2u, &hour, 1u)) {
      return false;
    }

    const uint8_t hour24 = fromBcd(hour & 0x1fu) % 12u + ((hour & 0x20u) ? 12u : 0u);
    if (!writeRegister(RTC_CONTROL2, control2 & ~(RTC_HOUR_12 | 1u))) {
      return false;
    }

    if (!writeRegister(2u, toBcd(hour24))) {
      return false;
    }
  }

  // read the EEPROM itself, not just its RAM mirror, so a failed earlier
  // programming attempt cannot masquerade as a persisted backup configuration
  if (!writeRegister(RTC_CONTROL1, control1 | RTC_EE_REFRESH_DISABLE)) {
    return false;
  }

  uint8_t liveBackup;
  if (!readRegisters(RTC_BACKUP, &liveBackup, 1u)) {
    writeRegister(RTC_CONTROL1, control1);
    return false;
  }

  // backup switching must be disabled for EEPROM reads as well as writes
  uint8_t backup = 0u;
  bool backupRead = writeRegister(RTC_BACKUP, liveBackup & ~RTC_BACKUP_MODE);
  if (backupRead) {
    backupRead = readBackupEeprom(&backup);
  }
  bool success = backupRead;
  const uint8_t desired = (backup & ~(RTC_BACKUP_MODE | RTC_CHARGE_ENABLE)) | RTC_BACKUP_DIRECT | RTC_FAST_EDGE;

  if (success && backup != desired) {
    // silver oxide is not rechargeable; preserve the calibration bit in this
    // register and leave every other EEPROM byte untouched
    success = writeRegister(RTC_BACKUP, desired & ~RTC_BACKUP_MODE);

    if (success) {
      success = writeRegister(RTC_EE_ADDRESS, RTC_BACKUP);
    }

    if (success) {
      success = writeRegister(RTC_EE_DATA, desired);
    }

    if (success) {
      success = writeRegister(RTC_EE_COMMAND, 0u);
    }

    if (success) {
      success = writeRegister(RTC_EE_COMMAND, 0x21u);
    }
    if (success) {
      sleep_ms(10);
      success = readBackupEeprom(&backup);
      if (success) {
        success = backup == desired;
      }
    }
  }

  // restore automatic refresh even if an EEPROM transfer failed
  const bool backupRestored = writeRegister(RTC_BACKUP, backupRead ? desired : liveBackup);
  const bool restored = writeRegister(RTC_CONTROL1, control1);
  return success && backupRestored && restored;
}

bool rv3028Read(RtcDateTime *date)
{
  uint8_t calendar[7];
  if (!readRegisters(0u, calendar, sizeof(calendar))) {
    return false;
  }

  // the RTC latches the whole calendar until STOP; no rollover retry is needed
  date->second = fromBcd(calendar[0] & 0x7fu);
  date->minute = fromBcd(calendar[1] & 0x7fu);
  date->hour = fromBcd(calendar[2] & 0x3fu);
  date->weekday = calendar[3] & 7u;
  date->day = fromBcd(calendar[4] & 0x3fu);
  date->month = fromBcd(calendar[5] & 0x1fu);
  date->year = fromBcd(calendar[6]);
  date->year += date->year >= 98u ? 1900u : 2000u;
  return true;
}

bool rv3028Write(const RtcDateTime *date)
{
  // writing seconds synchronizes the divider; send all seven fields in one burst
  uint8_t calendar[8];
  calendar[0] = 0u;
  calendar[1] = toBcd(date->second);
  calendar[2] = toBcd(date->minute);
  calendar[3] = toBcd(date->hour);
  calendar[4] = date->weekday;
  calendar[5] = toBcd(date->day);
  calendar[6] = toBcd(date->month);
  calendar[7] = toBcd(date->year % 100u);

  i2c_set_baudrate(RV3028_I2C, RV3028_SPEED);
  return i2c_write_timeout_us(RV3028_I2C, RV3028_ADDRESS, calendar, sizeof(calendar), false, RTC_I2C_TIMEOUT_US) == sizeof(calendar);
}

static bool readRegisters(uint8_t reg, uint8_t *data, size_t length)
{
  i2c_set_baudrate(RV3028_I2C, RV3028_SPEED);

  if (i2c_write_timeout_us(RV3028_I2C, RV3028_ADDRESS, &reg, 1u, true, RTC_I2C_TIMEOUT_US) != 1) {
    return false;
  }

  return i2c_read_timeout_us(RV3028_I2C, RV3028_ADDRESS, data, length, false, RTC_I2C_TIMEOUT_US) == (int)length;
}

static bool writeRegister(uint8_t reg, uint8_t value)
{
  const uint8_t data[2] = {reg, value};
  i2c_set_baudrate(RV3028_I2C, RV3028_SPEED);
  return i2c_write_timeout_us(RV3028_I2C, RV3028_ADDRESS, data, sizeof(data), false, RTC_I2C_TIMEOUT_US) == sizeof(data);
}

static bool waitEeprom(void)
{
  for (uint attempt = 0; attempt < RTC_EEPROM_TIMEOUT_MS; attempt++) {
    uint8_t status;
    if (!readRegisters(RTC_STATUS, &status, 1u)) {
      return false;
    }

    if (!(status & RTC_EE_BUSY)) {
      return true;
    }

    sleep_ms(1);
  }

  return false;
}

static bool readBackupEeprom(uint8_t *backup)
{
  if (!waitEeprom()) {
    return false;
  }

  if (!writeRegister(RTC_EE_ADDRESS, RTC_BACKUP)) {
    return false;
  }

  if (!writeRegister(RTC_EE_COMMAND, 0u)) {
    return false;
  }

  if (!writeRegister(RTC_EE_COMMAND, 0x22u)) {
    return false;
  }

  sleep_ms(1);
  if (!waitEeprom()) {
    return false;
  }

  return readRegisters(RTC_EE_DATA, backup, 1u);
}

static uint8_t fromBcd(uint8_t value)
{
  return (value >> 4) * 10u + (value & 15u);
}

static uint8_t toBcd(uint8_t value)
{
  return ((value / 10u) << 4) | (value % 10u);
}

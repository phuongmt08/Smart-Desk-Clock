/**
 * @file       ds1307.h
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-06
 * @author     Phuong Mai
 *
 * @brief      DS1307 RTC driver header file.
 *             Provides APIs for initializing the DS1307 real-time clock,
 *             setting and getting date/time, switching hour mode (12h/24h),
 *             and checking device readiness via I2C.
 *
 */
/* Includes ----------------------------------------------------------- */
#include "ds1307.h"

#include "err.h"

#include <string.h>
/* Private enumerate/structure ---------------------------------------- */
/* Private macros ----------------------------------------------------- */
// DS1307 register addresses
#define DS1307_REG_SECONDS    (0x00) /**< Seconds (bit7 = CH: oscillator stop flag). */
#define DS1307_REG_MINUTES    (0x01) /**< Minutes. */
#define DS1307_REG_HOURS      (0x02) /**< Hours (12h/24h + AM/PM). */
#define DS1307_REG_WEEKDAY    (0x03) /**< Day of week (1–7). */
#define DS1307_REG_DAY        (0x04) /**< Day of month (1–31). */
#define DS1307_REG_MONTH      (0x05) /**< Month (1–12). */
#define DS1307_REG_YEAR       (0x06) /**< Year (00–99). */

// Bit masks inside time registers
#define DS1307_SEC_CH_BIT     (0x80) /**< Seconds reg: CH=1 stops oscillator. */
#define DS1307_HOUR_12_24_BIT (0x40) /**< Hours reg: 1=12h mode, 0=24h mode. */
#define DS1307_HOUR_AMPM_BIT  (0x20) /**< Hours reg: AM/PM flag in 12h mode. */
/* Private variables -------------------------------------------------- */

/* Private function prototypes ---------------------------------------- */
/**
 * @brief Convert a Binary Coded Decimal (BCD) value to decimal.
 *
 * This function takes a BCD value from the DS1307 and converts
 * it to a human-readable decimal number.
 *
 * @param val BCD value
 * @return uint8_t Decimal value
 */
static inline uint8_t bcd_to_dec(uint8_t val);
/**
 * @brief Convert a decimal value to Binary Coded Decimal (BCD).
 *
 * This function takes a decimal number (0–99) and converts it to
 * its equivalent BCD format, which is required by DS1307 registers.
 *
 * @param val Decimal value (0–99)
 * @return uint8_t Value in BCD format
 */
static inline uint8_t dec_to_bcd(uint8_t val);
/**
 * @brief   Low-level helper to read multiple DS1307 registers.
 *
 * @param   me        DS1307 driver instance (I2C handle + context).
 * @param   start_reg First register address to read (0x00..0x3F).
 * @param   buf       Destination buffer for read data.
 * @param   len       Number of bytes to read.
 *
 * @return  DS1307_ERR_OK on success, error code otherwise.
 *
 * @note    Used internally by higher-level RTC functions.
 */
static ds1307_err_t ds1307_read_regs(ds1307_t *me, uint8_t start_reg, uint8_t *buf, uint16_t len);

/**
 * @brief   Low-level helper to write multiple DS1307 registers.
 *
 * @param   me        DS1307 driver instance (I2C handle + context).
 * @param   start_reg First register address to write (0x00..0x3F).
 * @param   buf       Source buffer containing data to write.
 * @param   len       Number of bytes to write.
 *
 * @return  DS1307_ERR_OK on success, error code otherwise.
 *
 * @note    Used internally by higher-level RTC functions.
 */
static ds1307_err_t ds1307_write_regs(ds1307_t *me, uint8_t start_reg, const uint8_t *buf, uint16_t len);
/* Function definitions ----------------------------------------------- */
ds1307_err_t ds1307_init(ds1307_t *me)
{
  if (!me || !me->i2c_is_device_ready || !me->i2c_read_at || !me->i2c_write_at)
    return DS1307_ERR_PARAM;
  return ds1307_is_ready(me);
}

ds1307_err_t ds1307_is_ready(ds1307_t *me)
{
  if (!me || !me->i2c_is_device_ready)
    return DS1307_ERR_PARAM;
  return me->i2c_is_device_ready(me->dev_addr) ? DS1307_OK : DS1307_ERR;
}

ds1307_err_t ds1307_get_time(ds1307_t *me, ds1307_time_t *time)
{
  if (!me || !time)
    return DS1307_ERR_PARAM;

  uint8_t      raw[3];
  ds1307_err_t e = ds1307_read_regs(me, DS1307_REG_SECONDS, raw, 3);
  if (e != DS1307_OK)
    return e;

  time->seconds = bcd_to_dec((uint8_t) (raw[0] & 0x7Fu));
  time->minutes = bcd_to_dec(raw[1]);

  const uint8_t hour = raw[2];
  if (hour & DS1307_HOUR_12_24_BIT)
  {
    // 12-hour mode
    time->is_12h = 1u;
    time->ampm   = (hour & DS1307_HOUR_AMPM_BIT) ? 1u : 0u;
    time->hours  = bcd_to_dec((uint8_t) (hour & 0x1Fu));  // 1..12
    if (time->hours < 1u || time->hours > 12u)
      return DS1307_ERR;
  }
  else
  {
    // 24-hour mode
    time->is_12h = 0u;
    time->ampm   = 0u;
    time->hours  = bcd_to_dec((uint8_t) (hour & 0x3Fu));  // 0..23
    if (time->hours > 23u)
      return DS1307_ERR;
  }

  return DS1307_OK;
}

ds1307_err_t ds1307_set_time(ds1307_t *me, const ds1307_time_t *time)
{
  if (!me || !time)
    return DS1307_ERR_PARAM;
  if (time->seconds > 59u || time->minutes > 59u)
    return DS1307_ERR_PARAM;

  uint8_t raw[3];
  raw[0] = (uint8_t) (dec_to_bcd(time->seconds) & (uint8_t) ~DS1307_SEC_CH_BIT);
  raw[1] = dec_to_bcd(time->minutes);

  if (time->is_12h)
  {
    // 12-hour
    if (time->hours < 1u || time->hours > 12u)
      return DS1307_ERR_PARAM;
    uint8_t hour_bcd = (uint8_t) (dec_to_bcd(time->hours) & 0x1Fu);
    raw[2] = (uint8_t) (DS1307_HOUR_12_24_BIT | (time->ampm ? DS1307_HOUR_AMPM_BIT : 0u) | hour_bcd);
  }
  else
  {
    // 24-hour
    if (time->hours > 23u)
      return DS1307_ERR_PARAM;
    uint8_t hour_bcd = (uint8_t) (dec_to_bcd(time->hours) & 0x3Fu);
    raw[2]           = hour_bcd;  // bit6=0 (24h), bit5=don't care
  }

  return ds1307_write_regs(me, DS1307_REG_SECONDS, raw, 3);
}
ds1307_err_t ds1307_set_mode(ds1307_t *me, const ds1307_time_t *time)
{
  if (!me || !time)
    return DS1307_ERR_PARAM;

  uint8_t hr_raw;

  if (time->is_12h)
  {
    // 12-hour
    if (time->hours < 1u || time->hours > 12u)
      return DS1307_ERR_PARAM;

    uint8_t hour_bcd = (uint8_t) (dec_to_bcd(time->hours) & 0x1Fu);
    hr_raw           = (uint8_t) (DS1307_HOUR_12_24_BIT | (time->ampm ? DS1307_HOUR_AMPM_BIT : 0u)  // AM/PM
                        | hour_bcd);
  }
  else
  {
    // 24-hour
    if (time->hours > 23u)
      return DS1307_ERR_PARAM;

    uint8_t hour_bcd = (uint8_t) (dec_to_bcd(time->hours) & 0x3Fu);
    hr_raw           = hour_bcd;  // bit6=0 (24h), bit5=don't care
  }

  return ds1307_write_regs(me, DS1307_REG_HOURS, &hr_raw, 1);
}
ds1307_err_t ds1307_get_date(ds1307_t *me, ds1307_date_t *date)
{
  if (!me || !date)
    return DS1307_ERR_PARAM;

  uint8_t      raw[4];
  ds1307_err_t error = ds1307_read_regs(me, DS1307_REG_WEEKDAY, raw, sizeof raw);
  if (error != DS1307_OK)
    return error;

  date->weekday = bcd_to_dec(raw[0]);                       // 1..7 (DS1307: Sunday=1)
  date->day     = bcd_to_dec(raw[1]);                       // 1..31
  date->month   = bcd_to_dec(raw[2]);                       // 1..12
  date->year    = (uint16_t) (2000u + bcd_to_dec(raw[3]));  // 2000..2099

  return DS1307_OK;
}

ds1307_err_t ds1307_set_date(ds1307_t *me, const ds1307_date_t *date)
{
  if (!me || !date)
    return DS1307_ERR_PARAM;
  if (date->weekday < 1u || date->weekday > 7u || date->day < 1u || date->day > 31u || date->month < 1u
      || date->month > 12u || date->year < 2000u || date->year > 2099u)
    return DS1307_ERR_PARAM;

  uint8_t raw[4];
  raw[0] = dec_to_bcd(date->weekday);
  raw[1] = dec_to_bcd(date->day);
  raw[2] = dec_to_bcd(date->month);
  raw[3] = dec_to_bcd((uint8_t) (date->year % 100u));

  return ds1307_write_regs(me, DS1307_REG_WEEKDAY, raw, sizeof raw);
}

/* Private definitions ----------------------------------------------- */

static inline uint8_t dec_to_bcd(uint8_t val)
{
  return ((val / 10) << 4) | (val % 10);
}

static inline uint8_t bcd_to_dec(uint8_t val)
{
  return ((val >> 4) * 10) + (val & 0x0F);
}
static ds1307_err_t ds1307_read_regs(ds1307_t *me, uint8_t start_reg, uint8_t *buf, uint16_t len)
{
  assert(me != NULL && buf != NULL);
  CHECK_ERR((me->i2c_read_at(me->dev_addr, start_reg, buf, len) == true), DS1307_ERR);
  return DS1307_OK;
}

static ds1307_err_t ds1307_write_regs(ds1307_t *me, uint8_t start_reg, const uint8_t *buf, uint16_t len)
{
  assert(me != NULL && buf != NULL);
  CHECK_ERR((me->i2c_write_at(me->dev_addr, start_reg, (uint8_t *) buf, len) == true), DS1307_ERR);
  return DS1307_OK;
}

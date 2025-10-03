/**
 * @file       bsp_rtc.c
 * @copyright  Copyright (C) 2019 ITRVN
 * @license    Fiot License
 * @version    1.0.0
 * @date       2025-08-06
 * @author     Phuong Mai
 *
 * @brief      BSP for DS1307 RTC. Provides APIs to read/write time using
 *             calendar_t for application layers.
 *
 * @note       Call bsp_rtc_init() before other functions. Returned weekday
 *             strings are constant and must not be modified.
 *
 * @example
 *
 */
/* Includes ----------------------------------------------------------- */
#include "bsp_rtc.h"

#include <time.h>

/* Private macros ----------------------------------------------------- */
#define BSP_RTC_I2C_HANDLE hi2c2
#define BSP_RTC_TIMEOUT_MS 100u
#define DS1307_ADDRESS     (0x68 << 1)
/* Private enumerate/structure ---------------------------------------- */
/* Public variables --------------------------------------------------- */
extern I2C_HandleTypeDef BSP_RTC_I2C_HANDLE;
/* Private variables -------------------------------------------------- */
static ds1307_t rtc;

/* Private function prototypes ---------------------------------------- */
/**
 * @brief Check if I2C device is ready/responding.
 * @param addr 7-bit I2C device address.
 * @return true if ready, false otherwise.
 */
static bool i2c_is_ready(uint8_t addr);

/**
 * @brief Read bytes from a device register over I2C.
 * @param addr   7-bit device address.
 * @param reg    Start register address.
 * @param p_data Output buffer to store read data.
 * @param len    Number of bytes to read.
 * @return true on success, false otherwise.
 */
static bool i2c_read_at(uint8_t addr, uint8_t reg, uint8_t *p_data, uint16_t len);

/**
 * @brief Write bytes to a device register over I2C.
 * @param addr   7-bit device address.
 * @param reg    Start register address.
 * @param p_data Input buffer with data to write.
 * @param len    Number of bytes to write.
 * @return true on success, false otherwise.
 */
static bool i2c_write_at(uint8_t addr, uint8_t reg, const uint8_t *p_data, uint16_t len);

/**
 * @brief Convert 12-hour format time to 24-hour.
 * @param h12   Hour in 12-hour format (1..12).
 * @param ampm  0 = AM, 1 = PM.
 * @return Hour in 24-hour format (0..23).
 */
static inline uint8_t h12_to_24(uint8_t h12, uint8_t ampm);

/**
 * @brief Convert 24-hour format time to 12-hour.
 * @param h24   Hour in 24-hour format (0..23).
 * @param h12   Output pointer for 12-hour value (1..12).
 * @param ampm  Output pointer for AM/PM flag (0 = AM, 1 = PM).
 */
static inline void h24_to_12(uint8_t h24, uint8_t *h12, uint8_t *ampm);

/**
 * @brief Check if year is a leap year.
 * @param year  Year (e.g., 2024).
 * @return true if leap year, false otherwise.
 */
static bool is_leap_year(uint16_t year);

/* Function definitions ----------------------------------------------- */

bsp_rtc_err_t bsp_rtc_init(void)
{
  rtc.dev_addr            = DS1307_ADDRESS;
  rtc.i2c_is_device_ready = i2c_is_ready;
  rtc.i2c_read_at         = i2c_read_at;
  rtc.i2c_write_at        = i2c_write_at;

  return ds1307_init(&rtc);
}

bsp_rtc_err_t bsp_get_time(bsp_rtc_time_t *time)
{
  if (!time)
    return DS1307_ERR_PARAM;
  return ds1307_get_time(&rtc, time);
}

bsp_rtc_err_t bsp_set_time(const bsp_rtc_time_t *time)
{
  if (!time)
    return DS1307_ERR_PARAM;
  return ds1307_set_time(&rtc, time);
}

bsp_rtc_err_t bsp_get_date(bsp_rtc_date_t *date)
{
  if (!date)
    return DS1307_ERR_PARAM;
  return ds1307_get_date(&rtc, date);
}

bsp_rtc_err_t bsp_set_date(const bsp_rtc_date_t *date)
{
  if (!date)
    return DS1307_ERR_PARAM;

  if (date->month < 1u || date->month > 12u || date->day < 1u || date->day > 31u)
    return DS1307_ERR_PARAM;
  if (date->weekday < 1u || date->weekday > 7u)
    return DS1307_ERR_PARAM;

  return ds1307_set_date(&rtc, date);
}

uint32_t bsp_rtc_get_seconds_in_day(void)
{
  bsp_rtc_time_t time;
  if (ds1307_get_time(&rtc, &time) != DS1307_OK)
  {
    return 0u;
  }
  uint8_t hours_24 = time.is_12h ? h12_to_24(time.hours, time.ampm) : time.hours;

  return (uint32_t) hours_24 * 3600u + (uint32_t) time.minutes * 60u + (uint32_t) time.seconds;
}
bsp_rtc_err_t bsp_rtc_switch_hour_mode(rtc_mode_t mode, bsp_rtc_time_t *t)
{
  if (mode == RTC_MODE_12H)
  {  // RTC_MODE_12sH
    if (t->is_12h == 0u)
    {  // 24h -> 12h
      uint8_t h12, ampm;
      h24_to_12(t->hours, &h12, &ampm);
      t->hours  = h12;   // 1..12
      t->ampm   = ampm;  // 0/1
      t->is_12h = 1u;
      return ds1307_set_mode(&rtc, t);
    }
  }
  else
  {  // RTC_MODE_24H
    if (t->is_12h == 1u)
    {                                            // 12h -> 24h
      t->hours  = h12_to_24(t->hours, t->ampm);  // 0..23
      t->ampm   = 0u;
      t->is_12h = 0u;
      return ds1307_set_mode(&rtc, t);
    }
  }
  return DS1307_OK;
}

uint8_t bsp_rtc_get_days_in_month(uint16_t year, uint8_t month)
{
  if (month < 1u || month > 12u)
  {
    return 0u;
  }

  static const uint8_t days_in_month[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  uint8_t              days            = days_in_month[month - 1u];

  if (month == 2u && is_leap_year(year))
  {
    days = 29u;
  }

  return days;
}
/* Private definitions ----------------------------------------------- */

static inline uint8_t h12_to_24(uint8_t h12, uint8_t ampm)
{
  if (h12 == 12u)
  {
    return ampm ? 12u : 0u;  // 12 PM = 12, 12 AM = 0
  }
  return h12 + (ampm ? 12u : 0u);
}
static inline void h24_to_12(uint8_t h24, uint8_t *h12, uint8_t *ampm)
{
  *ampm = (h24 >= 12u) ? 1u : 0u;  // AM = 0, PM = 1

  if (h24 == 0u)
  {
    *h12 = 12u;  // Midnight = 12 AM
  }
  else if (h24 <= 12u)
  {
    *h12 = (h24 == 12u) ? 12u : h24;  // 1-11 AM, 12 PM
  }
  else
  {
    *h12 = h24 - 12u;  // 1-11 PM
  }
}

static bool i2c_is_ready(uint8_t addr)
{
  return (HAL_I2C_IsDeviceReady(&BSP_RTC_I2C_HANDLE, addr, 1, BSP_RTC_TIMEOUT_MS) == HAL_OK);
}

static bool i2c_read_at(uint8_t addr, uint8_t reg, uint8_t *p_data, uint16_t len)
{
  return (
    HAL_I2C_Mem_Read(&BSP_RTC_I2C_HANDLE, addr, reg, I2C_MEMADD_SIZE_8BIT, p_data, len, BSP_RTC_TIMEOUT_MS)
    == HAL_OK);
}
static bool i2c_write_at(uint8_t addr, uint8_t reg, const uint8_t *p_data, uint16_t len)
{
  return (HAL_I2C_Mem_Write(&BSP_RTC_I2C_HANDLE, addr, reg, I2C_MEMADD_SIZE_8BIT, (uint8_t *) p_data, len,
                            BSP_RTC_TIMEOUT_MS)
          == HAL_OK);
}

uint8_t bsp_rtc_calc_weekday(uint16_t year, uint8_t month, uint8_t day)
{
  // Normalize month per Zeller: Mar=3..Jan=13, Feb=14 of previous year
  uint16_t y = year;
  uint8_t  m = month;
  if (m < 3u)
  {
    m = (uint8_t) (m + 12u);
    y = (uint16_t) (y - 1u);
  }

  uint16_t K = (uint16_t) (y % 100u);  // year of century
  uint16_t J = (uint16_t) (y / 100u);  // century

  // Zeller (Gregorian):
  // h = (d + [13(m+1)/5] + K + [K/4] + [J/4] + 5J) % 7
  // h=0->Saturday,1->Sunday,2->Monday,...,6->Friday
  uint16_t h = (uint16_t) ((uint16_t) day + (uint16_t) ((13u * (uint16_t) (m + 1u)) / 5u) + K + (K / 4u)
                           + (J / 4u) + (5u * J));
  h          = (uint16_t) (h % 7u);

  static const uint8_t map_h_to_iso[7] = { 6, 7, 1, 2, 3, 4, 5 };
  return map_h_to_iso[h];
}
static bool is_leap_year(uint16_t year)
{
  return ((year % 4u == 0u) && (year % 100u != 0u)) || (year % 400u == 0u);
}

// static bool is_valid_date(uint16_t year, uint8_t month, uint8_t day)
//{
//   if (year < 2000u || year > 2099u)
//     return false;
//   if (month < 1u || month > 12u)
//     return false;
//   if (day < 1u)
//     return false;
//
//   // Days in month lookup table
//   static const uint8_t days_in_month[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
//   uint8_t              max_days        = days_in_month[month - 1u];
//
//   // Handle February in leap years
//   if (month == 2u && is_leap_year(year))
//   {
//     max_days = 29u;
//   }
//   return (day <= max_days);
// }

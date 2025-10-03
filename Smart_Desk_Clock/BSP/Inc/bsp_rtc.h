/**
 * @file       bsp_rtc.h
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
 */
/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __BSP_RTC_H
#define __BSP_RTC_H
/* Includes ----------------------------------------------------------- */
#include "ds1307.h"

#include <stdbool.h>
/* Public macros ----------------------------------------------------- */

/* Public enumerate/structure ----------------------------------------- */
typedef enum
{
  RTC_MODE_12H,
  RTC_MODE_24H,
} rtc_mode_t;
typedef enum
{
  BSP_RTC_OK        = DS1307_OK,
  BSP_RTC_ERR       = DS1307_ERR,
  BSP_RTC_ERR_PARAM = DS1307_ERR_PARAM
} bsp_rtc_err_t;

typedef ds1307_time_t bsp_rtc_time_t;
typedef ds1307_date_t bsp_rtc_date_t;

/* Public function prototypes ----------------------------------------- */

/**
 * @brief Initialize DS1307 via BSP layer (wire I2C hooks & ping device).
 * @return true if initialized and device is ready; false otherwise.
 */
bsp_rtc_err_t bsp_rtc_init(void);

/**
 * @brief Read time-of-day from DS1307 (12h/24h info included).
 * @param time Output time structure.
 * @return DS1307_OK on success, error code otherwise.
 */
bsp_rtc_err_t bsp_get_time(bsp_rtc_time_t *time);

/**
 * @brief Write time-of-day to DS1307 (supports 12h/24h fields).
 * @param time Input time structure.
 * @return DS1307_OK on success, error code otherwise.
 */
bsp_rtc_err_t bsp_set_time(const bsp_rtc_time_t *time);

/**
 * @brief Read calendar date from DS1307 (year/month/day/weekday).
 * @param date Output date structure.
 * @return DS1307_OK on success, error code otherwise.
 */
bsp_rtc_err_t bsp_get_date(bsp_rtc_date_t *date);

/**
 * @brief Write calendar date to DS1307 (validates basic ranges).
 * @param date Input date structure.
 * @return DS1307_OK on success, error code otherwise.
 */
bsp_rtc_err_t bsp_set_date(const bsp_rtc_date_t *date);

/**
 * @brief Get seconds elapsed in the current day (00:00:00 → now).
 * @return Seconds in [0..86399]; 0 on error.
 */
uint32_t bsp_rtc_get_seconds_in_day(void);

/**
 * @brief Switch hour mode (12h/24h) and update provided time accordingly.
 * @param mode RTC_MODE_12H or RTC_MODE_24H
 * @param t    In/out time structure to be converted & written.
 * @return DS1307_OK on success, error code otherwise.
 */
bsp_rtc_err_t bsp_rtc_switch_hour_mode(rtc_mode_t mode, bsp_rtc_time_t *t);

/**
 * @brief Get number of days in a given month (handles leap years).
 * @param year  2000..2099
 * @param month 1..12
 * @return Days in month (28..31), or 0 if invalid input.
 */
uint8_t bsp_rtc_get_days_in_month(uint16_t year, uint8_t month);
/**
 * @brief Calculate day of week from given date
 *
 * @param[in] year  Full year (e.g. 2025)
 * @param[in] month Month number (1–12)
 * @param[in] day   Day of month (1–31)
 *
 * @return Day of week in range [0–6]
 */
uint8_t bsp_rtc_calc_weekday(uint16_t year, uint8_t month, uint8_t day);

#endif  //__BSP_RTC_H
/* End of file -------------------------------------------------------- */

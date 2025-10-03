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

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __DS1307_H
#define __DS1307_H

/* Includes ----------------------------------------------------------- */
#include "i2c.h"
#include "stm32f4xx_hal.h"

#include <stdbool.h>
/* Public defines ----------------------------------------------------- */
/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Structure to represent date and time information.
 *
 * Contains fields for year, month, day, hour, minute, second,
 * as well as weekday and AM/PM indicator for 12-hour format.
 */

typedef struct
{
  uint8_t hours;    // 24h: 0..23 | 12h: 1..12
  uint8_t minutes;  // 0..59
  uint8_t seconds;  // 0..59
  uint8_t is_12h;   // 0 = 24-hour, 1 = 12-hour
  uint8_t ampm;     // 12h=1; 0 = AM, 1 = PM
} ds1307_time_t;

typedef struct
{
  uint16_t year;     // 2000..2099
  uint8_t  month;    // 1..12
  uint8_t  day;      // 1..31
  uint8_t  weekday;  // 1..7 (DS1307: 1=Sunday)
} ds1307_date_t;
/**
 * @brief DS1307 error codes
 */
typedef enum
{
  DS1307_OK,
  DS1307_ERR,
  DS1307_ERR_PARAM
} ds1307_err_t;
typedef struct
{
  uint8_t dev_addr;  // I2C device address

  // Function pointers ---------------------------------------------------------
  bool (*i2c_is_device_ready)(uint8_t dev_addr);
  bool (*i2c_read_at)(uint8_t dev_addr, uint8_t reg, uint8_t *p_data, uint16_t len);
  bool (*i2c_write_at)(uint8_t dev_addr, uint8_t reg, const uint8_t *p_data, uint16_t len);
} ds1307_t;
/* Public variables --------------------------------------------------- */
extern I2C_HandleTypeDef hi2c2;
/* Public function prototypes ----------------------------------------- */

ds1307_err_t ds1307_init(ds1307_t *me);

ds1307_err_t ds1307_set_time(ds1307_t *me, const ds1307_time_t *time);

ds1307_err_t ds1307_get_time(ds1307_t *me, ds1307_time_t *time);

ds1307_err_t ds1307_get_date(ds1307_t *me, ds1307_date_t *date);

ds1307_err_t ds1307_set_date(ds1307_t *me, const ds1307_date_t *date);

ds1307_err_t ds1307_set_mode(ds1307_t *me, const ds1307_time_t *time);

ds1307_err_t ds1307_is_ready(ds1307_t *me);
#endif  // __DS1307_H

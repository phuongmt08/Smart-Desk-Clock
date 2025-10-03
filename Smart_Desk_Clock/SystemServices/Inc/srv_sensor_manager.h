/**
 * @file       srv_sensor_manager.h
 * @copyright  Copyright (C) 2019 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-18
 * @author     Chinh Nguyen
 *
 * @brief      Sensor Manager Service Header
 *
 * @details    Manages sensor data collection, processing, and storage using struct-based circular buffers.
 *             Collects raw samples from AHT20 (temperature/humidity) and PM2.5 sensors, applies median
 *             and average filtering, and stores processed data to flash memory with timestamps.
 *
 * @note       - Assumes periodic calls to update function; contains no internal timing logic
 *             - Uses middleware circular buffer and filter implementations
 *             - Flash storage uses dual-bank architecture for wear leveling
 */

#ifndef __SRV_SENSOR_MANAGER_H
#define __SRV_SENSOR_MANAGER_H

/* Includes ----------------------------------------------------------- */
#include "bsp_dust.h"
#include "bsp_flash.h"
#include "bsp_rtc.h"
#include "bsp_temp_humid.h"
#include "mw_filter.h"
#include "mw_struct_cbuffer.h"

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Sensor manager operation status codes
 */
typedef enum
{
  SRV_SENSOR_OK = 0,       /**< Operation completed successfully */
  SRV_SENSOR_ERR_NULL_PTR, /**< Null pointer provided as parameter */
  SRV_SENSOR_ERR_FLASH,    /**< Flash memory operation failed */
  SRV_SENSOR_ERR_EMPTY,    /**< Requested data is not available */
  SRV_SENSOR_ERR_UNKNOWN   /**< Unknown error occurred */
} srv_sensor_status_t;

/**
 * @brief Sensor manager configuration structure
 */
typedef struct
{
  uint16_t sampling_time_ms;    /**< Time interval between sensor samples in milliseconds */
  uint16_t sensitive_of_filter; /**< Number of raw samples used for median filtering */
} srv_sensor_manager_t;

/**
 * @brief Define new name for struct bsp_flash_data_sensor_t
 */
typedef bsp_flash_data_sensor_t srv_sensor_manager_output_t;

/* Private enumerate/structure ---------------------------------------- */
/* Not used */

/* Public macros ------------------------------------------------------ */
/* Not used */

/* Private macros ----------------------------------------------------- */
/* Not used */

/* Public variables --------------------------------------------------- */
/* Not used */

/* Private variables -------------------------------------------------- */
/* Not used */

/* Public function prototypes ----------------------------------------- */

/**
 * @brief Initialize the sensor manager.
 *
 * @param[in,out] mgr Pointer to the sensor manager instance to initialize.
 *
 * @note Must be called before using other functions. It sets default
 *       configuration values and initializes sensor/buffer subsystems.
 */
void srv_sensor_manager_init(srv_sensor_manager_t *mgr);

/**
 * @brief Update sensor readings and process data.
 *
 * @param[in,out] mgr  Pointer to the sensor manager instance.
 * @param[in]     date Pointer to RTC date structure for timestamping.
 * @param[in]     time Pointer to RTC time structure for timestamping.
 *
 * @note Should be called periodically based on the configured sampling time.
 *       Collects raw samples, applies filtering, and stores processed data to flash.
 */
void srv_sensor_manager_update(srv_sensor_manager_t *mgr, bsp_rtc_date_t *date, bsp_rtc_time_t *time);

/**
 * @brief Read processed sensor data from flash memory.
 *
 * @param[in]  mgr          Pointer to the sensor manager instance.
 * @param[in]  now_ts       Current timestamp (epoch) used as reference.
 * @param[in]  duration_sec Duration in seconds to look back from now_ts.
 * @param[out] out          Pointer to an array to store retrieved data entries.
 * @param[in]  max_entries  Maximum number of entries writable into @p out.
 * @param[out] out_count    Pointer to variable that will hold number of entries retrieved.
 *
 * @return Status code of type ::srv_sensor_status_t.
 *         - SRV_SENSOR_OK: success
 *         - SRV_SENSOR_ERR_EMPTY: no entries found in range
 *         - SRV_SENSOR_ERR_FLASH: flash read failed
 *         - SRV_SENSOR_ERR_NULL_PTR: invalid parameters passed
 *
 * @note Returned entries are ordered from newest to oldest.
 */
srv_sensor_status_t srv_sensor_manager_read_flash(srv_sensor_manager_t        *mgr,
                                                  uint32_t                     now_ts,
                                                  uint32_t                     duration_sec,
                                                  srv_sensor_manager_output_t *out,
                                                  uint32_t                     max_entries,
                                                  uint32_t                    *out_count);

/**
 * @brief Convert RTC date and time into a UNIX epoch timestamp.
 *
 * @param[in] date Pointer to RTC date structure.
 * @param[in] time Pointer to RTC time structure.
 *
 * @return Epoch timestamp (seconds since 1970-01-01 00:00:00 UTC).
 *
 * @note Useful for synchronizing sensor data with external systems
 *       or calculating durations relative to stored samples.
 */
uint32_t srv_sensor_manager_get_epoch(const ds1307_date_t *date, const ds1307_time_t *time);

/* Private function prototypes ---------------------------------------- */
/* Not used */

#endif /* __SRV_SENSOR_MANAGER_H */

/* End of file -------------------------------------------------------- */

/**
 * @file       mw_filter.h
 * @copyright  Copyright (C) 2025 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-19
 * @author     Chinh Nguyen
 *
 * @brief      Middleware Filter Module
 *
 * @details    Provides median and average filtering for sensor data.
 *             - Median filter is applied to raw samples
 *             - Average filter is applied to filtered samples before storage
 */

#ifndef INC_MW_FILTER_H_
#define INC_MW_FILTER_H_

/* Includes ----------------------------------------------------------- */
#include "bsp_flash.h"         /* For bsp_flash_data_sensor_t */
#include "mw_struct_cbuffer.h" /* For mw_struct_cbuffer_t */

/* Public defines ----------------------------------------------------- */
#define MW_FILTER_MAX_RAW_SAMPLES      (32u)   /*!< Maximum raw samples for median filter */
#define MW_FILTER_MAX_FILTERED_SAMPLES (8192u) /*!< Maximum filtered samples for averaging */
#define MW_FILTER_SENSOR_SAMPLE_SIZE   (12u)   /*!< Size of sensor_sample_t in bytes */

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Sensor sample structure
 */
typedef struct
{
  float    temp; /*!< Temperature in °C */
  float    hum;  /*!< Humidity in %RH */
  uint16_t pm25; /*!< PM2.5 value */
} sensor_sample_t;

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
 * @brief  Computes the median of each field from raw samples in circular buffer.
 *
 * @param[in]  raw_cbuf Raw circular buffer containing sensor_sample_t.
 * @param[in]  count    Number of samples (e.g., RAW_SAMPLES_FOR_MEDIAN).
 * @param[out] out      Pointer to store the median values.
 */
void mw_median_filter(mw_struct_cbuffer_t *raw_cbuf, uint32_t count, sensor_sample_t *out);

/**
 * @brief  Computes the average of filtered samples and packs into flash format.
 *
 * @param[in]  filtered_cbuf Filtered circular buffer containing sensor_sample_t.
 * @param[in]  count         Number of samples (e.g., FILTERED_FOR_AVERAGE).
 * @param[out] out           Pointer to store averaged values (scaled for flash).
 */
void mw_average_filter(mw_struct_cbuffer_t *filtered_cbuf, uint32_t count, bsp_flash_data_sensor_t *out);

/* Private function prototypes ---------------------------------------- */
/* Not used */

#endif /* INC_MW_FILTER_H_ */

/* End of file -------------------------------------------------------- */

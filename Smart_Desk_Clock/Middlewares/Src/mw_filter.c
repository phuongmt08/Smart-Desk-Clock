/**
 * @file       mw_filter.c
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-19
 * @author     Chinh Nguyen
 *
 * @brief      Filtering algorithms for sensor data (median, average, AQI).
 *
 * @note       Provides signal processing for Smart Desk Clock sensors.
 * @example    mw_filter.h
 *             Declares extern references and types for these functions.
 */

/* Includes ----------------------------------------------------------- */
#include "mw_filter.h"

#include <string.h>

/* Private defines ---------------------------------------------------- */
/* Private enumerate/structure ---------------------------------------- */
/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
/* Private variables -------------------------------------------------- */
/* Private function prototypes ---------------------------------------- */

/**
 * @brief Calculate AQI from PM2.5 concentration (US EPA standard)
 * @param pm25: PM2.5 concentration in μg/m³
 * @return AQI value (0-500)
 */
static uint16_t calculate_aqi(float pm25);

/**
 * @brief Computes the median of each field from raw samples in circular buffer.
 * @details Reads sensor_sample_t directly, sorts using bubble sort,
 *          and selects the median for each field (temp, hum, pm25, aqi).
 */
void mw_median_filter(mw_struct_cbuffer_t *raw_cbuf, uint32_t count, sensor_sample_t *out)
{
  if (!raw_cbuf)
    return;
  if (!out)
    return;
  if (count == 0)
    return;
  if (count > MW_FILTER_MAX_RAW_SAMPLES)
    return;

  // Read samples
  sensor_sample_t samples[MW_FILTER_MAX_RAW_SAMPLES];
  if (!mw_struct_cbuffer_read_all(raw_cbuf, samples, count))
  {
    memset(out, 0, sizeof(*out));
    return;  // Read error
  }

  // Temporary arrays for sorting
  float    temp_values[MW_FILTER_MAX_RAW_SAMPLES];
  float    hum_values[MW_FILTER_MAX_RAW_SAMPLES];
  uint16_t pm25_values[MW_FILTER_MAX_RAW_SAMPLES];

  // Copy values
  for (uint32_t i = 0; i < count; i++)
  {
    temp_values[i] = samples[i].temp;
    hum_values[i]  = samples[i].hum;
    pm25_values[i] = samples[i].pm25;
  }

  // Bubble sort
  for (uint32_t i = 0; i < count - 1; i++)
  {
    for (uint32_t j = 0; j < count - i - 1; j++)
    {
      if (temp_values[j] > temp_values[j + 1])
      {
        float tmp          = temp_values[j];
        temp_values[j]     = temp_values[j + 1];
        temp_values[j + 1] = tmp;
      }
      if (hum_values[j] > hum_values[j + 1])
      {
        float tmp         = hum_values[j];
        hum_values[j]     = hum_values[j + 1];
        hum_values[j + 1] = tmp;
      }
      if (pm25_values[j] > pm25_values[j + 1])
      {
        uint16_t tmp       = pm25_values[j];
        pm25_values[j]     = pm25_values[j + 1];
        pm25_values[j + 1] = tmp;
      }
    }
  }

  // Select median
  uint32_t mid = count / 2;
  out->temp    = temp_values[mid];
  out->hum     = hum_values[mid];
  out->pm25    = pm25_values[mid];
}

/**
 * @brief Computes the average of filtered samples and packs into flash format.
 * @details Reads sensor_sample_t directly, averages each field,
 *          and scales (temp/hum *10) for flash storage.
 */
void mw_average_filter(mw_struct_cbuffer_t *filtered_cbuf, uint32_t count, bsp_flash_data_sensor_t *out)
{
  if (!filtered_cbuf || !out || count == 0 || count > MW_FILTER_MAX_FILTERED_SAMPLES)
    return;

  // Read samples
  sensor_sample_t samples[MW_FILTER_MAX_FILTERED_SAMPLES];
  if (!mw_struct_cbuffer_read_all(filtered_cbuf, samples, count))
  {
    return;  // Read error
  }

  // Sum values
  float    temp_sum = 0.0f;
  float    hum_sum  = 0.0f;
  uint32_t pm25_sum = 0;

  for (uint32_t i = 0; i < count; i++)
  {
    temp_sum += samples[i].temp;
    hum_sum += samples[i].hum;
    pm25_sum += samples[i].pm25;
  }

  // Compute averages and scale
  out->temperature = (int16_t) (temp_sum * 10.0f / count);  // 0.1°C
  out->humidity    = (int16_t) (hum_sum * 10.0f / count);   // 0.1%RH
  out->pm25        = (uint16_t) (pm25_sum / count);

  // Calculate AQI from averaged PM2.5
  float avg_pm25 = (float) ((float) (pm25_sum / 10) / count);
  out->aqi       = calculate_aqi(avg_pm25);
}
/* Private definitions ----------------------------------------------- */
static uint16_t calculate_aqi(float pm25)
{
  /* AQI breakpoints for PM2.5 (μg/m³) */
  const float    bp[]  = { 0.0, 12.0, 35.4, 55.4, 150.4, 250.4, 350.4, 500.4 };
  const uint16_t aqi[] = { 0, 50, 100, 150, 200, 300, 400, 500 };

  if (pm25 <= bp[0])
    return aqi[0];
  if (pm25 >= bp[7])
    return aqi[7];

  uint8_t i;
  for (i = 1; i < 7; i++)
  {
    if (pm25 <= bp[i])
    {
      break;
    }
  }

  return (uint16_t) ((aqi[i] - aqi[i - 1]) / (bp[i] - bp[i - 1]) * (pm25 - bp[i - 1]) + aqi[i - 1]);
}
/* End of file -------------------------------------------------------- */
/**
 * @file       srv_sensor_manager.c
 * @copyright  Copyright (C) 2019 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-18
 * @author     Chinh Nguyen
 *
 * @brief      Sensor Manager Service Implementation
 *
 * @details    Implements sensor data collection, processing, and storage functionality.
 *             Uses circular buffers for raw and filtered data, applies median and average
 *             filters, and stores processed data to flash with timestamps.
 *
 * @note       - Requires periodic calls to srv_sensor_manager_update()
 *             - Uses RTC for timestamp generation
 *             - Implements data filtering using middleware functions
 */

/* Includes ----------------------------------------------------------- */
#include "srv_sensor_manager.h"

#include "mw_filter.h"
#include "mw_struct_cbuffer.h"

#include <math.h>
#include <string.h>
#include <time.h>

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
#define DEFAULT_SAMPLING_TIME_MS (2000) /*!< Default sampling interval: 2 seconds */
#define SAVE_INTERVAL_SEC        (450)  /*!< Fixed interval between flash saves: 7 minutes 30 seconds */
#define MAX_RAW_SAMPLES          (55)   /*!< Maximum number of raw samples for median filtering */
#define MAX_FILTERED_SAMPLES     (20)   /*!< Maximum number of filtered samples for averaging */
#define OUTPUT_POINTS \
  (96) /*!< Size of output circular buffer (stores 24 hours of data at 15-minute intervals) */

#define DEFAULT_FILTER_SENSITIVE     (55) /*!< Default number of samples for median filtering */
#define DEFAULT_FILTERED_SAMPLES_AVG (16) /*!< Default number of median samples for averaging */

#define FLASH_SECTOR_6_ADDR          0x08040000u
#define FLASH_SECTOR_7_ADDR          0x08060000u
#define FLASH_SIZE                   (128u * 1024u)

/* Public enumerate/structure ----------------------------------------- */
/* Not used */

/* Private enumerate/structure ---------------------------------------- */
/* Not used */

/* Public macros ------------------------------------------------------ */
/* Not used */

/* Private macros ----------------------------------------------------- */
/* Not used */

/* Public variables --------------------------------------------------- */
/* Not used */

/* Private variables -------------------------------------------------- */
static bsp_flash_dual_t   flash_storage;
static bsp_flash_status_t s_flash_status; /**< Status of the last flash operation */

static mw_struct_cbuffer_t raw_cbuf;      /**< Circular buffer for raw sensor samples */
static mw_struct_cbuffer_t filtered_cbuf; /**< Circular buffer for median-filtered samples */
static mw_struct_cbuffer_t output_cbuf;   /**< Circular buffer for output data (averaged samples) */

static sensor_sample_t raw_buffer_data[MAX_RAW_SAMPLES];           /**< Storage for raw sensor samples */
static sensor_sample_t filtered_buffer_data[MAX_FILTERED_SAMPLES]; /**< Storage for filtered samples */

static bsp_flash_data_sensor_t output_buffer_data[OUTPUT_POINTS]; /**< Storage for output data */

static uint32_t last_save_time; /**< Timestamp of the last flash save operation */

/* Public function prototypes ----------------------------------------- */
/* Not used */

/* Private function prototypes ---------------------------------------- */
static void          sensor_sample_take(sensor_sample_t *sample);
static uint32_t      rtc_datetime_to_epoch(const ds1307_date_t *date, const ds1307_time_t *time);
static bsp_rtc_err_t rtc_epoch_to_datetime(uint32_t epoch, ds1307_date_t *date, ds1307_time_t *time);

/* Public function definitions ---------------------------------------- */
void srv_sensor_manager_init(srv_sensor_manager_t *mgr)
{
  /* Validate input parameters */
  if (!mgr)
    return;

  /* Initialize dual flash storage */
  bsp_flash_dual_init(&flash_storage, FLASH_SECTOR_6_ADDR, FLASH_SIZE, FLASH_SECTOR_7_ADDR, FLASH_SIZE);

  /* Initialize circular buffers */
  mw_struct_cbuffer_init(&raw_cbuf, raw_buffer_data, sizeof(sensor_sample_t), DEFAULT_FILTER_SENSITIVE);
  mw_struct_cbuffer_init(&filtered_cbuf, filtered_buffer_data, sizeof(sensor_sample_t),
                         DEFAULT_FILTERED_SAMPLES_AVG);
  mw_struct_cbuffer_init(&filtered_cbuf, filtered_buffer_data, sizeof(sensor_sample_t),
                         DEFAULT_FILTERED_SAMPLES_AVG);
  mw_struct_cbuffer_init(&output_cbuf, output_buffer_data, sizeof(bsp_flash_data_sensor_t), OUTPUT_POINTS);

  /* Initialize last save time */
  last_save_time = 0;

  /* Initialize sensor hardware */
  bsp_temp_humid_init();
  bsp_dust_init();
}
uint32_t filtered_for_average;
void     srv_sensor_manager_update(srv_sensor_manager_t *mgr, bsp_rtc_date_t *date, bsp_rtc_time_t *time)
{
  /* Validate input parameters */
  if (!mgr)
    return;

  /* 1. Collect new sensor sample */
  sensor_sample_t new_sample;
  sensor_sample_take(&new_sample);
  mw_struct_cbuffer_write(&raw_cbuf, &new_sample);

  /* 2. Process raw samples when buffer is full */
  if (mw_struct_cbuffer_count(&raw_cbuf) >= mgr->sensitive_of_filter)
  {
    /* Apply median filter to raw samples */
    sensor_sample_t median;
    mw_median_filter(&raw_cbuf, mgr->sensitive_of_filter, &median);

    /* Store filtered result and reset raw buffer */
    mw_struct_cbuffer_write(&filtered_cbuf, &median);
    mw_struct_cbuffer_reset(&raw_cbuf);

    /* 3. Calculate number of median samples needed for averaging */
    double time_per_median = (double) (mgr->sensitive_of_filter * mgr->sampling_time_ms) / 1000.0;
    filtered_for_average   = (uint32_t) round((double) SAVE_INTERVAL_SEC / time_per_median);

    /* Clamp value to valid range */
    if (filtered_for_average < 1)
      filtered_for_average = 1;
    if (filtered_for_average > MAX_FILTERED_SAMPLES)
      filtered_for_average = MAX_FILTERED_SAMPLES;

    /* Get current timestamp */
    uint32_t timestamp = srv_sensor_manager_get_epoch(date, time);
    if (timestamp == 0)
      return; /* RTC not available */

    /* 4. Process filtered samples when buffer is full and save interval has elapsed */
    if (mw_struct_cbuffer_count(&filtered_cbuf) >= filtered_for_average
        && (last_save_time == 0
            || (timestamp - last_save_time) >= (SAVE_INTERVAL_SEC - filtered_for_average)))
    {
      /* Apply average filter to filtered samples */
      bsp_flash_data_sensor_t avg_data;
      mw_average_filter(&filtered_cbuf, filtered_for_average, &avg_data);
      avg_data.timestamp = timestamp;

      /* Store to flash and output buffer */
      s_flash_status = bsp_flash_write_sensor(&flash_storage, &avg_data);
      mw_struct_cbuffer_write(&output_cbuf, &avg_data);
      mw_struct_cbuffer_reset(&filtered_cbuf);
      last_save_time = timestamp;
    }
  }
}

srv_sensor_status_t srv_sensor_manager_read_flash(srv_sensor_manager_t        *mgr,
                                                  uint32_t                     now_ts,
                                                  uint32_t                     duration_sec,
                                                  srv_sensor_manager_output_t *out,
                                                  uint32_t                     max_entries,
                                                  uint32_t                    *out_count)
{
  /* Validate input parameters */
  if (!mgr || !out || !out_count || max_entries == 0u)
    return SRV_SENSOR_ERR_NULL_PTR;

  /* Read raw data from flash */
  bsp_flash_data_sensor_t raw_entries[max_entries];
  uint32_t                count =
    bsp_flash_read_sensor_recent(&flash_storage, now_ts, duration_sec, raw_entries, max_entries);
  /* Handle case where no data is available */
  if (count == 0u)
  {
    *out_count = 0u;
    return SRV_SENSOR_ERR_EMPTY;
  }

  /* Copy data to output array */
  for (uint32_t i = 0; i < count; i++)
  {
    out[i].timestamp   = raw_entries[i].timestamp;
    out[i].timestamp   = raw_entries[i].timestamp;
    out[i].temperature = raw_entries[i].temperature;
    out[i].humidity    = raw_entries[i].humidity;
    out[i].pm25        = raw_entries[i].pm25;
    out[i].aqi         = raw_entries[i].aqi;
    out[i].humidity    = raw_entries[i].humidity;
    out[i].pm25        = raw_entries[i].pm25;
    out[i].aqi         = raw_entries[i].aqi;
  }

  *out_count = count;
  return SRV_SENSOR_OK;
}

uint32_t srv_sensor_manager_get_epoch(const ds1307_date_t *date, const ds1307_time_t *time)
{
  return rtc_datetime_to_epoch(date, time);
  return rtc_datetime_to_epoch(date, time);
}
/* Private function definitions --------------------------------------- */
static void sensor_sample_take(sensor_sample_t *sample)
{
  /* Read temperature and humidity */
  float                   temp, hum;
  bsp_temp_humid_status_t err = bsp_temp_humid_get_data(&temp, &hum);

  if (err == BSP_TEMP_HUMID_OK)
  {
    sample->temp = temp;
    sample->hum  = hum;
    sample->hum  = hum;
  }
  else
  {
    sample->temp = 0.0f;
    sample->hum  = 0.0f;
    sample->hum  = 0.0f;
  }

  /* Read PM2.5 */
  float pm25;
  if (bsp_dust_get_data(&pm25) == BSP_DUST_OK)
  {
    sample->pm25 = (uint16_t) (pm25 * 10 * 0.85);
  }
  else
  {
    sample->pm25 = 0;
  }
}

static uint32_t rtc_datetime_to_epoch(const ds1307_date_t *date, const ds1307_time_t *time)
{
  if (!date || !time)
    return 0u;

  if (date->month < 1u || date->month > 12u || date->day < 1u || date->day > 31u)
    return 0u;
  if (time->hours > 23u || time->minutes > 59u || time->seconds > 59u)
    return 0u;

  uint8_t h24;
  if (time->is_12h)
  {
    h24 = time->hours;
    if (time->ampm == 1)
    {
      if (h24 != 12)
        h24 += 12;
    }
    else
    {
      if (h24 == 12)
        h24 = 0;
    }
  }
  else
  {
    h24 = time->hours;
  }

  struct tm tm = { 0 };
  tm.tm_year   = (int) date->year - 1900;
  tm.tm_mon    = (int) date->month - 1;
  tm.tm_mday   = (int) date->day;
  tm.tm_hour   = (int) h24;
  tm.tm_min    = (int) time->minutes;
  tm.tm_sec    = (int) time->seconds;
  tm.tm_isdst  = 0;

  time_t t = mktime(&tm);
  if (t < 0)
    return 0u;
  if (t < 0)
    return 0u;

  return (uint32_t) t;
  return (uint32_t) t;
}

static bsp_rtc_err_t rtc_epoch_to_datetime(uint32_t epoch, ds1307_date_t *date, ds1307_time_t *time)
{
  if (!date || !time)
    return BSP_RTC_ERR_PARAM;

  time_t     t        = (time_t) epoch;
  struct tm *timeinfo = gmtime(&t);
  if (!timeinfo)
    return BSP_RTC_ERR;
  if (!timeinfo)
    return BSP_RTC_ERR;

  date->year    = (uint16_t) (timeinfo->tm_year + 1900);
  date->month   = (uint8_t) (timeinfo->tm_mon + 1);
  date->day     = (uint8_t) timeinfo->tm_mday;
  date->weekday = (uint8_t) ((timeinfo->tm_wday == 0) ? 7 : timeinfo->tm_wday + 1);

  time->hours   = (uint8_t) timeinfo->tm_hour;
  time->minutes = (uint8_t) timeinfo->tm_min;
  time->seconds = (uint8_t) timeinfo->tm_sec;
  time->is_12h  = 0u;
  time->ampm    = 0u;

  return DS1307_OK;
}

/* End of file -------------------------------------------------------- */

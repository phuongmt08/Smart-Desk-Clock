/**
 * @file       bsp_temp_humid.c
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-10
 * @author     Chinh Nguyen
 *
 * @brief      BSP wrapper for AHT20 temperature/humidity sensor.
 *             Provides high-level init and data acquisition with BSP-specific error codes.
 */

/* Includes ----------------------------------------------------------- */
#include "bsp_temp_humid.h"

#include "aht20.h"
#include "i2c.h"  // hi2c2

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
/* Not used */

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
// AHT20 driver instance
static aht20_t aht20_dev;
static bool    aht20_inited = false;

/* Private function prototypes ---------------------------------------- */
static bool                    i2c_ready(uint8_t dev_addr);
static bool                    i2c_write(uint8_t dev_addr, const uint8_t *p_data, uint16_t len);
static bool                    i2c_read(uint8_t dev_addr, uint8_t *p_data, uint16_t len);
static bsp_temp_humid_status_t convert_err(aht20_err_t err);

/* Function definitions ----------------------------------------------- */
bsp_temp_humid_status_t bsp_temp_humid_init(void)
{
  aht20_dev.dev_addr            = AHT20_I2C_ADDR;
  aht20_dev.i2c_is_device_ready = i2c_ready;
  aht20_dev.i2c_write           = i2c_write;
  aht20_dev.i2c_read            = i2c_read;

  aht20_err_t st = aht20_init(&aht20_dev);
  if (st == AHT20_OK)
  {
    aht20_inited = true;
  }
  else
  {
    aht20_inited = false;
  }
  return convert_err(st);
}

bsp_temp_humid_status_t bsp_temp_humid_reset(void)
{
  if (!aht20_inited)
    return BSP_TEMP_HUMID_ERR_NOT_INIT;
  return convert_err(aht20_reset(&aht20_dev));
}

bsp_temp_humid_status_t bsp_temp_humid_get_data(float *temp, float *hum)
{
  if (!aht20_inited)
    return BSP_TEMP_HUMID_ERR_NOT_INIT;
  if (!temp || !hum)
    return BSP_TEMP_HUMID_ERR_PARAM;
  return convert_err(aht20_read_data(&aht20_dev, temp, hum));
}

bsp_temp_humid_status_t bsp_temp_humid_get_raw(uint32_t *raw_temp, uint32_t *raw_hum)
{
  if (!aht20_inited)
    return BSP_TEMP_HUMID_ERR_NOT_INIT;
  if (!raw_temp || !raw_hum)
    return BSP_TEMP_HUMID_ERR_PARAM;
  return convert_err(aht20_read_raw(&aht20_dev, raw_temp, raw_hum));
}

bsp_temp_humid_status_t bsp_temp_humid_get_status(uint8_t *status)
{
  if (!aht20_inited)
    return BSP_TEMP_HUMID_ERR_NOT_INIT;
  if (!status)
    return BSP_TEMP_HUMID_ERR_PARAM;
  return convert_err(aht20_get_status(&aht20_dev, status));
}

/* Private definitions ----------------------------------------------- */

static bool i2c_ready(uint8_t dev_addr)
{
  return (HAL_I2C_IsDeviceReady(&hi2c2, dev_addr, 2, BSP_TEMP_HUMID_I2C_TIMEOUT) == HAL_OK);
}

static bool i2c_write(uint8_t dev_addr, const uint8_t *p_data, uint16_t len)
{
  return (HAL_I2C_Master_Transmit(&hi2c2, dev_addr, (uint8_t *) p_data, len, BSP_TEMP_HUMID_I2C_TIMEOUT)
          == HAL_OK);
}

static bool i2c_read(uint8_t dev_addr, uint8_t *p_data, uint16_t len)
{
  return (HAL_I2C_Master_Receive(&hi2c2, dev_addr, p_data, len, BSP_TEMP_HUMID_I2C_TIMEOUT) == HAL_OK);
}

static bsp_temp_humid_status_t convert_err(aht20_err_t err)
{
  switch (err)
  {
  case AHT20_OK: return BSP_TEMP_HUMID_OK;
  case AHT20_ERR_PARAM: return BSP_TEMP_HUMID_ERR_PARAM;
  case AHT20_ERR_COMM: return BSP_TEMP_HUMID_ERR_COMM;
  case AHT20_ERR_TIMEOUT: return BSP_TEMP_HUMID_ERR_TIMEOUT;
  case AHT20_ERR_CALIB: return BSP_TEMP_HUMID_ERR_CALIB;
  default: return BSP_TEMP_HUMID_ERR_UNKNOWN;
  }
}
/* End of file -------------------------------------------------------- */

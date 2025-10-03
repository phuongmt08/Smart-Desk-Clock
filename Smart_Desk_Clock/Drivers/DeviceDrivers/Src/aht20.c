/**
 * @file       aht20.c
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-10
 * @author     Chinh Nguyen
 *
 * @brief      AHT20 Temperature & Humidity Sensor Driver
 *
 * @note
 */

/* Includes ----------------------------------------------------------- */
#include "aht20.h"

#include "bsp_delay.h"

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
#define AHT20_CMD_SOFT_RESET    (0xBA) /**< Soft reset command */
#define AHT20_STATUS_CALIBRATED (0x08) /**< Calibration status bit */
#define AHT20_STATUS_BUSY       (0x80) /**< Busy status bit */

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
/* Not used */

/* Private function prototypes ---------------------------------------- */
/**
 * @brief  Perform a soft reset of the AHT20
 *
 * @param[in]  me  Pointer to device object
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 */
static aht20_err_t aht20_soft_reset(aht20_t *me);

/**
 * @brief  Send a command sequence to the AHT20
 *
 * @param[in]  me    Pointer to device object
 * @param[in]  cmd   Pointer to command data
 * @param[in]  len   Length of command data
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 */
static aht20_err_t aht20_send_cmd(aht20_t *me, const uint8_t *cmd, uint8_t len);

/**
 * @brief  Read the status byte from the AHT20
 *
 * @param[in]   me      Pointer to device object
 * @param[out]  status  Pointer to store status byte
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 */
static aht20_err_t aht20_read_status(aht20_t *me, uint8_t *status);

/**
 * @brief  Wait until sensor is not busy
 *
 * @param[in]  me          Pointer to device object
 * @param[in]  timeout_ms  Timeout in milliseconds
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_TIMEOUT: Timeout error
 */
static aht20_err_t aht20_wait_ready(aht20_t *me, uint32_t timeout_ms);

/* Function definitions ----------------------------------------------- */
aht20_err_t aht20_init(aht20_t *me)
{
  if (!me || !me->i2c_is_device_ready || !me->i2c_write || !me->i2c_read)
    return AHT20_ERR_PARAM;

  if (!me->i2c_is_device_ready(me->dev_addr))
    return AHT20_ERR_COMM;

  // Soft reset
  if (aht20_soft_reset(me) != AHT20_OK)
    return AHT20_ERR_COMM;

  // Send calibration command
  uint8_t cmd[] = { 0xBE, 0x08, 0x00 };  // AHT20_CMD_CALIBRATE
  if (aht20_send_cmd(me, cmd, sizeof(cmd)) != AHT20_OK)
    return AHT20_ERR_COMM;

  // Verify calibration flag
  uint8_t status;
  if (aht20_read_status(me, &status) != AHT20_OK)
    return AHT20_ERR_COMM;
  if (!(status & AHT20_STATUS_CALIBRATED))
    return AHT20_ERR_CALIB;

  return AHT20_OK;
}

aht20_err_t aht20_is_ready(aht20_t *me)
{
  if (!me || !me->i2c_is_device_ready)
    return AHT20_ERR_PARAM;
  return me->i2c_is_device_ready(me->dev_addr) ? AHT20_OK : AHT20_ERR_COMM;
}

aht20_err_t aht20_reset(aht20_t *me)
{
  return aht20_soft_reset(me);
}

aht20_err_t aht20_get_status(aht20_t *me, uint8_t *status)
{
  return aht20_read_status(me, status);
}

aht20_err_t aht20_read_raw(aht20_t *me, uint32_t *raw_temp, uint32_t *raw_hum)
{
  if (!me || !raw_temp || !raw_hum)
    return AHT20_ERR_PARAM;

  uint8_t cmd[] = { 0xAC, 0x33, 0x00 };  // AHT20_CMD_TRIGGER_MEAS
  if (aht20_send_cmd(me, cmd, sizeof(cmd)) != AHT20_OK)
    return AHT20_ERR_COMM;

  if (aht20_wait_ready(me, 100) != AHT20_OK)
    return AHT20_ERR_TIMEOUT;

  uint8_t raw[6];
  if (!me->i2c_read(me->dev_addr, raw, 6))
    return AHT20_ERR_COMM;

  *raw_hum  = ((uint32_t) raw[1] << 12) | ((uint32_t) raw[2] << 4) | (raw[3] >> 4);
  *raw_temp = (((uint32_t) raw[3] & 0x0F) << 16) | ((uint32_t) raw[4] << 8) | raw[5];

  return AHT20_OK;
}

aht20_err_t aht20_read_data(aht20_t *me, float *temperature, float *humidity)
{
  if (!me || !temperature || !humidity)
    return AHT20_ERR_PARAM;

  uint32_t    raw_temp, raw_hum;
  aht20_err_t st = aht20_read_raw(me, &raw_temp, &raw_hum);
  if (st != AHT20_OK)
    return st;

  *humidity    = ((float) raw_hum / 1048576.0f) * 100.0f;
  *temperature = ((float) raw_temp / 1048576.0f) * 200.0f - 50.0f;

  return AHT20_OK;
}

/* Private definitions ----------------------------------------------- */
static aht20_err_t aht20_soft_reset(aht20_t *me)
{
  if (!me || !me->i2c_write)
    return AHT20_ERR_PARAM;

  uint8_t cmd = AHT20_CMD_SOFT_RESET;
  if (!me->i2c_write(me->dev_addr, &cmd, 1))
    return AHT20_ERR_COMM;

  bsp_delay(40);  // wait reset
  return AHT20_OK;
}

static aht20_err_t aht20_send_cmd(aht20_t *me, const uint8_t *cmd, uint8_t len)
{
  if (!me || !me->i2c_write)
    return AHT20_ERR_PARAM;
  return me->i2c_write(me->dev_addr, cmd, len) ? AHT20_OK : AHT20_ERR_COMM;
}

static aht20_err_t aht20_read_status(aht20_t *me, uint8_t *status)
{
  if (!me || !me->i2c_read || !status)
    return AHT20_ERR_PARAM;
  return me->i2c_read(me->dev_addr, status, 1) ? AHT20_OK : AHT20_ERR_COMM;
}

static aht20_err_t aht20_wait_ready(aht20_t *me, uint32_t timeout_ms)
{
  uint8_t  status;
  uint32_t elapsed = 0;

  while (elapsed < timeout_ms)
  {
    if (aht20_read_status(me, &status) == AHT20_OK)
    {
      if (!(status & AHT20_STATUS_BUSY))
      {
        return AHT20_OK;
      }
    }
    bsp_delay(5);
    elapsed += 5;
  }
  return AHT20_ERR_TIMEOUT;
}

/* End of file -------------------------------------------------------- */

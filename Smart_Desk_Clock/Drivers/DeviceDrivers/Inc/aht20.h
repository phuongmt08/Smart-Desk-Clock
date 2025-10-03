/**
 * @file       aht20.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-10
 * @author     Chinh Nguyen
 *
 * @brief      AHT20 Temperature & Humidity Sensor Driver
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef INC_AHT20_H_
#define INC_AHT20_H_

/* Includes ----------------------------------------------------------- */
#include <stdbool.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
/**
 * @brief Default I2C address of AHT20 (7-bit)
 */
#define AHT20_I2C_ADDR (0x38 << 1) /**< Shifted left for HAL (8-bit format) */

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Error codes for AHT20 driver
 */
typedef enum
{
  AHT20_OK = 0,      /**< Operation successful */
  AHT20_ERR_PARAM,   /**< Invalid argument (NULL pointer, etc.) */
  AHT20_ERR_COMM,    /**< I2C communication error */
  AHT20_ERR_TIMEOUT, /**< Timeout waiting for device */
  AHT20_ERR_CALIB,   /**< Calibration failed */
  AHT20_ERR_UNKNOWN  /**< Unknown/unexpected error */
} aht20_err_t;

/**
 * @brief AHT20 device abstraction
 */
typedef struct
{
  uint8_t dev_addr;                                                       /**< I2C device address */
  bool (*i2c_is_device_ready)(uint8_t dev_addr);                          /**< Check if device ready */
  bool (*i2c_write)(uint8_t dev_addr, const uint8_t *data, uint16_t len); /**< Write data */
  bool (*i2c_read)(uint8_t dev_addr, uint8_t *data, uint16_t len);        /**< Read data */
} aht20_t;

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
 * @brief  Initialize AHT20 sensor (reset + calibration)
 *
 * @param[in]  me  Pointer to device object
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 *  - AHT20_ERR_CALIB: Calibration failed
 */
aht20_err_t aht20_init(aht20_t *me);

/**
 * @brief  Check if sensor is ready on I2C bus
 *
 * @param[in]  me  Pointer to device object
 *
 * @return
 *  - AHT20_OK: Device responded
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 */
aht20_err_t aht20_is_ready(aht20_t *me);

/**
 * @brief  Reset the AHT20 sensor
 *
 * @param[in]  me  Pointer to device object
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 */
aht20_err_t aht20_reset(aht20_t *me);

/**
 * @brief  Get the current status register from AHT20
 *
 * @param[in]   me      Pointer to device object
 * @param[out]  status  Pointer to store status byte
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 */
aht20_err_t aht20_get_status(aht20_t *me, uint8_t *status);

/**
 * @brief  Read temperature and humidity values (converted to float)
 *
 * @param[in]   me           Pointer to device object
 * @param[out]  temperature  Pointer to store temperature in °C
 * @param[out]  humidity     Pointer to store relative humidity in %RH
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 *  - AHT20_ERR_TIMEOUT: Timeout error
 */
aht20_err_t aht20_read_data(aht20_t *me, float *temperature, float *humidity);

/**
 * @brief  Read raw sensor values (before conversion)
 *
 * @param[in]   me        Pointer to device object
 * @param[out]  raw_temp  Pointer to store raw temperature value
 * @param[out]  raw_hum   Pointer to store raw humidity value
 *
 * @return
 *  - AHT20_OK: Success
 *  - AHT20_ERR_PARAM: Invalid parameter
 *  - AHT20_ERR_COMM: Communication error
 *  - AHT20_ERR_TIMEOUT: Timeout error
 */
aht20_err_t aht20_read_raw(aht20_t *me, uint32_t *raw_temp, uint32_t *raw_hum);

#endif /* INC_AHT20_H_ */

/* End of file -------------------------------------------------------- */

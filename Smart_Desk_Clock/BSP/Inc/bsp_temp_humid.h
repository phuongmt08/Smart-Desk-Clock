/**
 * @file       bsp_temp_humid.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-10
 * @author     Chinh Nguyen
 *
 * @brief      BSP wrapper for AHT20 temperature/humidity sensor
 *
 * @note

 */

#ifndef INC_BSP_TEMP_HUMID_H_
#define INC_BSP_TEMP_HUMID_H_

/* Includes ----------------------------------------------------------- */
#include <stdbool.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
/** @brief Default I2C timeout (ms) for communication with AHT20 */
#define BSP_TEMP_HUMID_I2C_TIMEOUT 100u

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief BSP-specific error codes for temperature/humidity service
 */
typedef enum
{
  BSP_TEMP_HUMID_OK = 0,       /**< Operation successful */
  BSP_TEMP_HUMID_ERR_PARAM,    /**< Invalid argument */
  BSP_TEMP_HUMID_ERR_NOT_INIT, /**< Sensor not initialized */
  BSP_TEMP_HUMID_ERR_COMM,     /**< Communication failure */
  BSP_TEMP_HUMID_ERR_TIMEOUT,  /**< Timeout waiting for sensor */
  BSP_TEMP_HUMID_ERR_CALIB,    /**< Calibration failed */
  BSP_TEMP_HUMID_ERR_UNKNOWN   /**< Unexpected error */
} bsp_temp_humid_status_t;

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
 * @brief Initialize AHT20 at BSP layer
 * @return BSP_TEMP_HUMID_OK if successful, error code otherwise
 */
bsp_temp_humid_status_t bsp_temp_humid_init(void);

/**
 * @brief Reset the AHT20 sensor
 * @return BSP_TEMP_HUMID_OK if successful, error code otherwise
 */
bsp_temp_humid_status_t bsp_temp_humid_reset(void);

/**
 * @brief Get temperature and humidity from AHT20
 * @param temp Pointer to store temperature in °C
 * @param hum  Pointer to store relative humidity in %RH
 * @return BSP_TEMP_HUMID_OK if successful, error code otherwise
 */
bsp_temp_humid_status_t bsp_temp_humid_get_data(float *temp, float *hum);

/**
 * @brief Get raw temperature/humidity values from AHT20
 * @param raw_temp Pointer to store raw temperature
 * @param raw_hum  Pointer to store raw humidity
 * @return BSP_TEMP_HUMID_OK if successful, error code otherwise
 */
bsp_temp_humid_status_t bsp_temp_humid_get_raw(uint32_t *raw_temp, uint32_t *raw_hum);

/**
 * @brief Read status register of AHT20
 * @param status Pointer to store status byte
 * @return BSP_TEMP_HUMID_OK if successful, error code otherwise
 */
bsp_temp_humid_status_t bsp_temp_humid_get_status(uint8_t *status);

#endif /* INC_BSP_TEMP_HUMID_H_ */

/* End of file -------------------------------------------------------- */

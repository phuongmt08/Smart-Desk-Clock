/**
 * @file       gp2y1014au.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-08
 * @author     Chinh Nguyen
 *
 * @brief      GP2Y1014AU Dust Sensor Driver
 *
 * @note
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef INC_GP2Y1014AU_H_
#define INC_GP2Y1014AU_H_

/* Includes ----------------------------------------------------------- */
#include "stm32f4xx_hal.h"

#include <stdbool.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief GP2Y1014 error codes
 */
typedef enum
{
  GP2Y1014_OK = 0,   /**< Operation successful */
  GP2Y1014_ERR,      /**< General error */
  GP2Y1014_ERR_PARAM /**< Invalid parameter */
} gp2y1014_err_t;

/**
 * @brief GP2Y1014 handle structure
 */
typedef struct
{
  void (*set_led)(bool state);       /**< Function to set LED state */
  bool (*read_adc)(uint16_t *value); /**< Function to read ADC value */
  void (*delay_us)(uint32_t us);     /**< Function to delay in microseconds */

  float vo_clean_air; /**< Typical output voltage in clean air (V) */
  float sensitivity;  /**< Sensitivity (V/(mg/m³)) */
} gp2y1014_t;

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
 * @brief  Initialize the GP2Y1014 sensor
 *
 * @param[in]  handle  Pointer to a gp2y1014_t handle structure
 *
 * @return
 *  - GP2Y1014_OK: Success
 *  - GP2Y1014_ERR_PARAM: Invalid parameter
 */
gp2y1014_err_t gp2y1014_init(gp2y1014_t *handle);

/**
 * @brief  Read dust density from the GP2Y1014
 *
 * @param[in]   handle        Pointer to a gp2y1014_t handle structure
 * @param[out]  dust_density  Pointer to store measured dust density (mg/m³)
 *
 * @return
 *  - GP2Y1014_OK: Success
 *  - GP2Y1014_ERR_PARAM: Invalid parameter
 *  - GP2Y1014_ERR: Measurement error
 */
gp2y1014_err_t gp2y1014_read_data(gp2y1014_t *handle, float *dust_density);

#endif /* INC_GP2Y1014AU_H_ */

/* End of file -------------------------------------------------------- */

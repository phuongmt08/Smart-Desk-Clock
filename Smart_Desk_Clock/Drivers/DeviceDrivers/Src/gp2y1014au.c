/**
 * @file       gp2y1014au.c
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

/* Includes ----------------------------------------------------------- */
#include "gp2y1014au.h"

#include "err.h"

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
#define LED_PULSE_WIDTH_US (280)   /**< LED pulse width in microseconds */
#define SAMPLING_DELAY_US  (40)    /**< Delay before ADC sampling in microseconds */
#define CYCLE_TIME_US      (10000) /**< Total measurement cycle time in microseconds */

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
 * @brief  Perform a measurement cycle
 *
 * @param[in]   handle      Pointer to a gp2y1014_t handle structure
 * @param[out]  adc_value   Pointer to store ADC value
 *
 * @return
 *  - GP2Y1014_OK: Success
 *  - GP2Y1014_ERR: Measurement error
 */
static gp2y1014_err_t gp2y1014_measure(gp2y1014_t *handle, uint16_t *adc_value);

/* Function definitions ----------------------------------------------- */
gp2y1014_err_t gp2y1014_init(gp2y1014_t *handle)
{
  CHECK_PARAM(handle != NULL, GP2Y1014_ERR_PARAM);
  CHECK_PARAM(handle->set_led != NULL, GP2Y1014_ERR_PARAM);
  CHECK_PARAM(handle->read_adc != NULL, GP2Y1014_ERR_PARAM);
  CHECK_PARAM(handle->delay_us != NULL, GP2Y1014_ERR_PARAM);

  // Set default calibration values (from datasheet)
  handle->vo_clean_air = 0.9f;  // Typical output in clean air (V)
  handle->sensitivity  = 0.5f;  // Sensitivity (V/(mg/m³))

  return GP2Y1014_OK;
}

gp2y1014_err_t gp2y1014_read_data(gp2y1014_t *handle, float *dust_density)
{
  CHECK_PARAM(handle != NULL, GP2Y1014_ERR_PARAM);
  CHECK_PARAM(dust_density != NULL, GP2Y1014_ERR_PARAM);

  uint16_t adc_value;
  CHECK_ERR((gp2y1014_measure(handle, &adc_value) == GP2Y1014_OK), GP2Y1014_ERR);

  // Convert ADC value to voltage
  float voltage = (adc_value * 5.0f) / 4095.0f;

  // Calculate dust density using formula from datasheet
  // Dust Density (mg/m³) = (Vo - Vo_clean_air) / sensitivity
  *dust_density = (voltage - handle->vo_clean_air) / handle->sensitivity;

  // Ensure non-negative value
  if (*dust_density < 0)
    *dust_density = 0;

  return GP2Y1014_OK;
}

/* Private definitions ----------------------------------------------- */
static gp2y1014_err_t gp2y1014_measure(gp2y1014_t *handle, uint16_t *adc_value)
{
  // Turn on LED
  handle->set_led(true);

  // Wait for specified pulse width
  handle->delay_us(LED_PULSE_WIDTH_US);

  // Wait for sampling delay
  handle->delay_us(SAMPLING_DELAY_US);

  // Read ADC value
  CHECK_ERR(handle->read_adc(adc_value), GP2Y1014_ERR);

  // Turn off LED
  handle->set_led(false);

  // Wait for remainder of cycle time
  handle->delay_us(CYCLE_TIME_US - LED_PULSE_WIDTH_US - SAMPLING_DELAY_US);

  return GP2Y1014_OK;
}

/* End of file -------------------------------------------------------- */

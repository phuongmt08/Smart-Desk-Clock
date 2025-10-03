/**
 * @file       bsp_dust.c
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-22
 * @author     Chinh Nguyen
 *
 * @brief      Board Support Package for GP2Y1014AU Dust Sensor
 */

/* Includes ----------------------------------------------------------- */
#include "bsp_dust.h"

#include "adc.h"
#include "bsp_delay.h"
#include "gp2y1014au.h"
#include "gpio.h"
#include "tim.h"

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
#define GP2Y1014_LED_PIN       (GPIO_PIN_1) /**< Dust sensor LED pin */
#define GP2Y1014_LED_GPIO_PORT (GPIOB)      /**< Dust sensor LED port */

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
static gp2y1014_t dust_handle; /**< GP2Y1014 driver handle */

/* External variables ------------------------------------------------- */
extern ADC_HandleTypeDef hadc1; /**< ADC handle */

/* Private function prototypes ---------------------------------------- */
static void              set_led(bool state);
static bool              read_adc(uint16_t *value);
static bsp_dust_status_t convert_err(gp2y1014_err_t err);

/* Function definitions ----------------------------------------------- */
void bsp_dust_init(void)
{
  // Ensure LED is off initially
  HAL_GPIO_WritePin(GP2Y1014_LED_GPIO_PORT, GP2Y1014_LED_PIN, GPIO_PIN_RESET);

  // Initialize driver with low-level functions
  dust_handle.set_led  = set_led;
  dust_handle.read_adc = read_adc;
  dust_handle.delay_us = bsp_delay_us;

  gp2y1014_init(&dust_handle);

  // Set default calibration values (from datasheet)
  dust_handle.vo_clean_air = 0.09f;    // Typical output in clean air (V)
  dust_handle.sensitivity  = 0.0005f;  // Sensitivity (V/(ug/m³))
}

bsp_dust_status_t bsp_dust_get_data(float *dust_density)
{
  gp2y1014_err_t err = gp2y1014_read_data(&dust_handle, dust_density);
  return convert_err(err);
}

bsp_dust_status_t bsp_dust_get_aqi(uint16_t *aqi)
{
  if (!aqi)
    return BSP_DUST_ERR_PARAM;

  float          dust_density = 0;
  gp2y1014_err_t err          = gp2y1014_read_data(&dust_handle, &dust_density);
  if (err != GP2Y1014_OK)
    return convert_err(err);

  // Simple AQI conversion placeholder (user can implement real formula)
  *aqi = (uint16_t) (dust_density * 10);

  return BSP_DUST_OK;
}

/* Private definitions ----------------------------------------------- */
static void set_led(bool state)
{
  HAL_GPIO_WritePin(GP2Y1014_LED_GPIO_PORT, GP2Y1014_LED_PIN, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static bool read_adc(uint16_t *value)
{
  if (HAL_ADC_Start(&hadc1) != HAL_OK)
    return false;

  if (HAL_ADC_PollForConversion(&hadc1, 100) != HAL_OK)
  {
    HAL_ADC_Stop(&hadc1);
    return false;
  }

  *value = HAL_ADC_GetValue(&hadc1);
  HAL_ADC_Stop(&hadc1);
  return true;
}

static bsp_dust_status_t convert_err(gp2y1014_err_t err)
{
  switch (err)
  {
  case GP2Y1014_OK: return BSP_DUST_OK;
  case GP2Y1014_ERR_PARAM: return BSP_DUST_ERR_PARAM;
  case GP2Y1014_ERR: return BSP_DUST_ERR;
  default: return BSP_DUST_ERR_COMM;
  }
}

/* End of file -------------------------------------------------------- */

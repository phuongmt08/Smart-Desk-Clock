/**
 * @file       bsp_dust.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-22
 * @author     Chinh Nguyen
 *
 * @brief      Board Support Package for GP2Y1014AU Dust Sensor
 *
 * @note
 * @example    main.c
 *             Example of using dust sensor
 */

#ifndef INC_BSP_DUST_H_
#define INC_BSP_DUST_H_

/* Includes ----------------------------------------------------------- */
#include <stdbool.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief BSP-specific error codes for dust sensor
 */
typedef enum
{
  BSP_DUST_OK = 0,    /**< Operation successful */
  BSP_DUST_ERR_PARAM, /**< Invalid argument */
  BSP_DUST_ERR_COMM,  /**< Communication failure */
  BSP_DUST_ERR        /**< General error */
} bsp_dust_status_t;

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
 * @brief  Initialize dust sensor at BSP layer
 */
void bsp_dust_init(void);

/**
 * @brief  Get dust density from GP2Y1014
 *
 * @param[out]  dust_density  Pointer to store dust density
 *
 * @return BSP_DUST_OK if success, otherwise error code
 */
bsp_dust_status_t bsp_dust_get_data(float *dust_density);

/**
 * @brief  Get AQI calculated from dust density
 *
 * @param[out]  aqi  Pointer to store AQI value
 *
 * @return BSP_DUST_OK if success, otherwise error code
 */
bsp_dust_status_t bsp_dust_get_aqi(uint16_t *aqi);

#endif /* INC_BSP_DUST_H_ */

/* End of file -------------------------------------------------------- */

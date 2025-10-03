/**
 * @file       bsp_touch.h
 * @license    This project is for academic and educational purposes under the ITR Internship Program.
 * @version    1.0.0
 * @date       2025-08-05
 * @author     Bach Pham
 * @brief      Touchpad BSP (Board Support Package) header file
 * @note       This file provides the interface for the touchpad BSP.
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __BSP_TOUCH_H
#define __BSP_TOUCH_H

/* Includes ----------------------------------------------------------- */
#include "driver_touchpad.h"
#include "stm32f4xx_hal.h"

#include <stdint.h>

/* Public defines ----------------------------------------------------- */

// Define GPIO pins for touchpad clock
#define TOUCH_CLK_GPIO_Port  GPIOB
#define TOUCH_CLK_Pin        GPIO_PIN_4
// Define GPIO pins for touchpad data
#define TOUCH_DATA_GPIO_Port GPIOB
#define TOUCH_DATA_Pin       GPIO_PIN_5

// Define duration of state
#ifndef BSP_TOUCH_DEBOUNCE_MS
#define BSP_TOUCH_DEBOUNCE_MS 50
#endif
#ifndef BSP_TOUCH_RELEASE_MS
#define BSP_TOUCH_RELEASE_MS 150
#endif
#ifndef BSP_TOUCH_DOUBLE_MS
#define BSP_TOUCH_DOUBLE_MS 200
#endif
#ifndef BSP_TOUCH_SLEEP_MS
#define BSP_TOUCH_SLEEP_MS 300
#endif
#ifndef BSP_TOUCH_HOLD_MS
#define BSP_TOUCH_HOLD_MS 1500
#endif

#define BSP_TOUCH_KEY_HOLD_MS 500

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Touch states
 */
typedef enum
{
  BSP_TOUCH_IDLE,
  BSP_TOUCH_DEBOUNCE,
  BSP_TOUCH_PRESSED,
  BSP_TOUCH_WAIT_SECOND,
  BSP_TOUCH_HOLD_DETECTED
} bsp_touch_state_t;

/**
 * @brief Touch action flags
 */
typedef enum
{
  BSP_TOUCH_EVENT_NONE,
  BSP_TOUCH_EVENT_CLICK,
  BSP_TOUCH_EVENT_DOUBLE_CLICK,
  BSP_TOUCH_EVENT_HOLD,
  BSP_TOUCH_EVENT_SLEEP
} bsp_touch_event_t;

typedef enum
{
  BSP_TOUCH_ACTIVE_HIGH = 0,  // pressed = 1
  BSP_TOUCH_ACTIVE_LOW        // pressed = 0
} bsp_touch_active_t;

typedef enum
{
  BSP_TP_OK        = TP_OK,
  BSP_TP_ERR       = TP_ERR,
  BSP_TP_ERR_PARAM = TP_ERR_PARAM,
} bsp_tp_err_t;

extern volatile uint8_t touch_awake;

/* Public function prototypes ----------------------------------------- */

/**
 * @brief       Initializes the touchpad BSP.
 */
bsp_tp_err_t bsp_touch_init(void);

/**
 * @brief      Update touchpad event
 */
bsp_touch_event_t bsp_touch_event(void);

uint8_t bsp_touch_get_pressed_key_release(void);

uint8_t bsp_touch_take_activity(void);

#endif

/* End of file -------------------------------------------------------- */

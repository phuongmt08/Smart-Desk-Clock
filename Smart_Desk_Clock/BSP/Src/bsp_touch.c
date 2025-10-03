/**
 * @file       bsp_touch.c
 * @license    This project is for academic and educational purposes under the ITR Internship Program.
 * @version    1.0.0
 * @date       2025-08-05
 * @author     Bach Pham
 * @brief      Touchpad BSP (Board Support Package) source file
 * @note       This file provides the implementation for the touchpad BSP.
 */

/* Includes ----------------------------------------------------------- */

#include "bsp_touch.h"

#include "bsp_delay.h"
#include "bsp_touch.h"
#include "gpio.h"
#include "stdint.h"
#include "stm32f4xx_hal.h"
volatile uint8_t touch_awake = 0;

/* Private variables -------------------------------------------------- */
static bsp_touch_state_t s_state            = BSP_TOUCH_IDLE;
static uint32_t          s_last_tick        = 0;
static uint32_t          s_press_start_tick = 0;
static uint8_t           s_pending_single   = 0;
static volatile uint8_t  b_activity_latch   = 0;
static touchpad_t        tp;

static inline void tp_delay_us(uint32_t us)
{
  bsp_delay_us(us);
}
/**
 * @brief       Gets the currently pressed key on the touchpad.
 * @retval      The key code (number) of the pressed key.
 */

static uint8_t bsp_touch_get_pressed_key(void);

static int tp_read_data(void);

static void tp_set_clk(int level);

static void bsp_touch_signal_activity(void);

/* Private function prototypes ---------------------------------------- */
uint8_t bsp_touch_take_activity(void)
{
  uint8_t temp     = b_activity_latch;
  b_activity_latch = 0;
  return temp;
}
bsp_tp_err_t bsp_touch_init(void)
{
  tp.set_clk   = tp_set_clk;
  tp.read_data = tp_read_data;
  tp.delay_us  = tp_delay_us;
  tp.num_keys  = TP_KEYS_8;  // 8 or 16 keys
  tp.wire_mode = TP_WIRE_SIMPLE;
  tp.t_high_us = 0;
  tp.t_low_us  = 0;
  return tp_init(&tp);
}

bsp_touch_event_t bsp_touch_event(void)
{
  uint32_t now     = HAL_GetTick();
  uint8_t  pressed = (bsp_touch_get_pressed_key() != 0);

  switch (s_state)
  {
  case BSP_TOUCH_IDLE:
    if (pressed)
    {
      s_state     = BSP_TOUCH_DEBOUNCE;
      s_last_tick = now;
    }
    else if ((now - s_last_tick) > BSP_TOUCH_SLEEP_MS)
    {
      s_last_tick = now;
      return BSP_TOUCH_EVENT_SLEEP;
    }
    break;

  case BSP_TOUCH_DEBOUNCE:
    if ((now - s_last_tick) >= BSP_TOUCH_DEBOUNCE_MS)
    {
      if (pressed)
      {
        s_state            = BSP_TOUCH_PRESSED;
        s_press_start_tick = now;
      }
      else
      {
        s_state = BSP_TOUCH_IDLE;
      }
    }
    break;

  case BSP_TOUCH_PRESSED:
    if ((now - s_press_start_tick <= BSP_TOUCH_RELEASE_MS) && (!pressed))
    {
      if (s_pending_single)
      {
        s_pending_single = 0;
        s_state          = BSP_TOUCH_IDLE;
        return BSP_TOUCH_EVENT_DOUBLE_CLICK;
      }
      else
      {
        s_pending_single = 1;
        s_last_tick      = now;
        s_state          = BSP_TOUCH_WAIT_SECOND;
      }
    }
    else if ((now - s_press_start_tick) >= BSP_TOUCH_RELEASE_MS && pressed)
    {
      if ((now - s_press_start_tick) >= BSP_TOUCH_HOLD_MS)
      {
        s_state          = BSP_TOUCH_HOLD_DETECTED;
        s_pending_single = 0;
        return BSP_TOUCH_EVENT_HOLD;
      }
    }
    else if ((now - s_press_start_tick) > BSP_TOUCH_RELEASE_MS && !pressed)
    {
      s_state = BSP_TOUCH_IDLE;
    }
    break;

  case BSP_TOUCH_WAIT_SECOND:
    if (pressed)
    {
      s_state            = BSP_TOUCH_DEBOUNCE;
      s_last_tick        = now;
      s_press_start_tick = now;
    }
    else if ((now - s_last_tick) >= BSP_TOUCH_DOUBLE_MS)
    {
      s_pending_single = 0;
      s_state          = BSP_TOUCH_IDLE;
      return BSP_TOUCH_EVENT_CLICK;
    }
    break;

  case BSP_TOUCH_HOLD_DETECTED:
    if (!pressed)
    {
      s_state = BSP_TOUCH_IDLE;
    }
    break;

  default: s_state = BSP_TOUCH_IDLE; break;
  }

  return BSP_TOUCH_EVENT_NONE;
}

static uint8_t bsp_touch_get_pressed_key(void)
{
  uint8_t key = 0;
  tp_read_single_key(&tp, &key);
  if (key != 0u)
    bsp_touch_signal_activity();
  return key;
}
uint8_t bsp_touch_get_pressed_key_release(void)
{
  static uint8_t  last_key  = 0;
  static uint32_t expire_ts = 0;

  uint8_t key = 0;
  tp_read_single_key(&tp, &key);

  if (key != 0)
  {
    last_key  = key;
    expire_ts = HAL_GetTick() + BSP_TOUCH_KEY_HOLD_MS;
    bsp_touch_signal_activity();
    return last_key;
  }

  if (last_key != 0 && (int32_t) (HAL_GetTick() - expire_ts) < 0)
  {
    return last_key;
    bsp_touch_signal_activity();
  }

  last_key = 0;
  return 0;
}
static void bsp_touch_signal_activity(void)
{
  b_activity_latch = 1;
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == GPIO_PIN_5)
  {
    touch_awake = 1;
    bsp_touch_signal_activity();
  }
}
static void tp_set_clk(int level)
{
  HAL_GPIO_WritePin(TOUCH_CLK_GPIO_Port, TOUCH_CLK_Pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static int tp_read_data(void)
{
  return HAL_GPIO_ReadPin(TOUCH_DATA_GPIO_Port, TOUCH_DATA_Pin) == GPIO_PIN_SET;
}
/* End of file -------------------------------------------------------- */

/**
 * @file       driver_touchpad.c
 * @license    This project is for academic and educational purposes under the ITR Internship Program.
 * @version    1.0.0
 * @date       2025-08-05
 * @author     Bach Pham
 *
 * @brief      The source file for the touchpad driver.
 *
 * @note       This file contains the implementation of the touchpad driver functions, including
 *             initialization and reading raw data from the touchpad.
 */

/* Includes ----------------------------------------------------------- */
#include "driver_touchpad.h"

#include "bsp_delay.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Private includes --------------------------------------------------- */
/* Private defines ---------------------------------------------------- */
/* Private enumerate/structure ---------------------------------------- */
/* Private macros ----------------------------------------------------- */

#define TP_CHECK(expr) \
  do                   \
  {                    \
    if (!(expr))       \
      return TP_ERR;   \
  } while (0)

/* Private variables -------------------------------------------------- */
/* Private function prototypes ---------------------------------------- */

static inline void tp_clock_pulse_(touchpad_t *me);

/* Public implementations --------------------------------------------------- */

tp_err_t tp_init(touchpad_t *me)
{
  TP_CHECK(me != NULL);
  TP_CHECK(me->set_clk != NULL);
  TP_CHECK(me->read_data != NULL);
  TP_CHECK(me->delay_us != NULL);

  if (me->num_keys != TP_KEYS_8 && me->num_keys != TP_KEYS_16)
    me->num_keys = TP_KEYS_8;

  if (me->t_high_us == 0)
    me->t_high_us = 100;
  if (me->t_low_us == 0)
    me->t_low_us = 100;

  /* Note: No hardware init here — BSP must configure GPIOs & power-on timing. */
  return TP_OK;
}

tp_err_t tp_is_ready(touchpad_t *me)
{
  TP_CHECK(me != NULL);
  TP_CHECK(me->set_clk != NULL);
  TP_CHECK(me->read_data != NULL);
  TP_CHECK(me->delay_us != NULL);
  return TP_OK;
}

tp_err_t tp_read_raw(touchpad_t *me, uint16_t *p_bits)
{
  TP_CHECK(me != NULL && p_bits != NULL);
  TP_CHECK(tp_is_ready(me) == TP_OK);

  uint16_t bits = 0;

  /* Some TTP229 variants output Data-Valid pulse (SDO); current wiring uses
     simple shift via CLK+DATA. Active-low: DATA=0 => key bit = 1. */
  const int n = (int) me->num_keys;

  for (int i = 0; i < n; ++i)
  {
    tp_clock_pulse_(me);
    int d = me->read_data(); /* 0/1 logic */
    if (d == 0)              /* active-low -> pressed */
      bits |= (1U << i);
  }

  *p_bits = bits;
  return TP_OK;
}

tp_err_t tp_read_single_key(touchpad_t *me, uint8_t *p_key)
{
  TP_CHECK(me != NULL && p_key != NULL);
  uint16_t raw = 0;
  TP_CHECK(tp_read_raw(me, &raw) == TP_OK);

  uint8_t   key = 0, cnt = 0;
  const int n = (int) me->num_keys;

  for (int i = 0; i < n; ++i)
  {
    if (raw & (1U << i))
    {
      key = (uint8_t) (i + 1);
      ++cnt;
      if (cnt > 1)
        break;
    }
  }
  bsp_delay(2);
  *p_key = (cnt == 1) ? key : 0;
  return TP_OK;
}

/* Private implementations -------------------------------------------------- */
static inline void tp_clock_pulse_(touchpad_t *me)
{
  /* LOW period */
  me->set_clk(0);
  me->delay_us(me->t_low_us);

  /* HIGH period */
  me->set_clk(1);
  me->delay_us(me->t_high_us);
}

/* End of file -------------------------------------------------------- */

/**
 * @file       driver_touchpad.h
 * @license    This project is for academic and educational purposes under the ITR Internship Program.
 * @version    1.0.0
 * @date       2025-08-05
 * @author     Bach Pham
 * @brief      The header file for the touchpad driver.
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __DRIVER_TOUCHPAD_H
#define __DRIVER_TOUCHPAD_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ----------------------------------------------------------- */
#include <stdbool.h>
#include <stdint.h>

  /* Public defines ----------------------------------------------------- */
  /* Public enumerate/structure ----------------------------------------- */

  /**
   * @brief Touchpad error codes
   */
  typedef enum
  {
    TP_OK = 0,
    TP_ERR,
    TP_ERR_PARAM
  } tp_err_t;

  /**
   * @brief Number of keys (mode)
   */
  typedef enum
  {
    TP_KEYS_8  = 8,
    TP_KEYS_16 = 16
  } tp_keys_t;

  /**
   * @brief Wire protocol mode
   * @note  Current implementation supports simple clock-data shift (not I2C).
   */
  typedef enum
  {
    TP_WIRE_SIMPLE = 0
  } tp_wire_t;

  /**
   * @brief Touchpad handle with callbacks
   */
  typedef struct
  {
    /* Hardware callbacks (must be provided) -------------------------------- */
    void (*set_clk)(int level);    /* 0=LOW, !=0=HIGH */
    int (*read_data)(void);        /* return 0/1 (logical level on DATA) */
    void (*delay_us)(uint32_t us); /* microsecond delay */

    /* Configuration --------------------------------------------------------- */
    tp_keys_t num_keys;  /* 8 or 16 keys (default 8) */
    tp_wire_t wire_mode; /* currently TP_WIRE_SIMPLE */
    uint16_t  t_high_us; /* CLK high time (default 10us) */
    uint16_t  t_low_us;  /* CLK low time  (default 10us) */

    /* Reserved/user context ------------------------------------------------- */
    void *user; /* optional user pointer */
  } touchpad_t;

  /* Public function prototypes ----------------------------------------- */
  /**
   * @brief  Initialize touchpad handle (sanity checks only)
   * @param  me  pointer to touchpad handle (callbacks must be set)
   * @return TP_OK on success
   */
  tp_err_t tp_init(touchpad_t *me);

  /**
   * @brief  Quick readiness check (callbacks present)
   * @param  me  pointer to touchpad handle
   * @return TP_OK if ready
   */
  tp_err_t tp_is_ready(touchpad_t *me);

  /**
   * @brief  Read raw bitmap of keys (LSB=key0/TP0)
   * @param  me      pointer to touchpad handle
   * @param  p_bits  out bitmap: bit[i]=1 means key i pressed (active-low sensing)
   * @return TP_OK on success
   */
  tp_err_t tp_read_raw(touchpad_t *me, uint16_t *p_bits);

  /**
   * @brief  Read single pressed key id (1..N) if exactly one key is active
   * @param  me     pointer to touchpad handle
   * @param  p_key  out key index (1..num_keys), 0 if none/invalid (multi-press)
   * @return TP_OK on success
   */
  tp_err_t tp_read_single_key(touchpad_t *me, uint8_t *p_key);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* __DRIVER_TOUCHPAD_H */

/* End of file -------------------------------------------------------- */

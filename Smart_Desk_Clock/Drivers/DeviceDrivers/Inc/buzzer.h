/**
 * @file       buzzer.h
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-06

 * @author     Phuong Mai
 *
 * @brief      Buzzer driver header file.
 *             Provides APIs to initialize the buzzer hardware,
 *             play individual notes with specified frequency, duration, and volume,
 *             and play melodies defined as sequences of notes.
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __BUZZER_H
#define __BUZZER_H
/* Includes ----------------------------------------------------------- */
#include "stm32f4xx_hal.h"

#include <stdbool.h>

/* Public defines ----------------------------------------------------- */
#define PWMBUZ htim5
/* Public enumerate/structure ----------------------------------------- */
typedef struct
{
  bool (*set_pwm)(uint32_t freq_hz, uint8_t duty_percent);
  bool (*start)(void);
  void (*stop)(void);
} buzzer_t;
typedef enum
{
  BUZZER_OK,
  BUZZER_ERR,
  BUZZER_ERR_PARAM
} buzzer_err_t;
typedef struct
{
  buzzer_t bz;
  uint8_t  volume_percent;
  uint8_t  is_inited;
} buzzer_param_t;
/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */

/* Public function prototypes ----------------------------------------- */

buzzer_err_t buzzer_init(buzzer_param_t *me, buzzer_t *bz);

buzzer_err_t buzzer_set_volume(buzzer_param_t *me, uint8_t volume_percent);

buzzer_err_t buzzer_tone(buzzer_param_t *me, uint32_t freq_hz);

buzzer_err_t buzzer_off(buzzer_param_t *me);

#endif

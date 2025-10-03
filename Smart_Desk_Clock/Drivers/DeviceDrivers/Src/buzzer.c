/**
 * @file       buzzer.c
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

/* Includes ----------------------------------------------------------- */
#include "buzzer.h"

#include "err.h"
#include "tim.h"
/* Private defines ---------------------------------------------------- */
/* Public variables --------------------------------------------------- */

extern TIM_HandleTypeDef htim5;
/* Private variables -------------------------------------------------- */
/* Private function prototypes ---------------------------------------- */
/* Function definitions ----------------------------------------------- */

buzzer_err_t buzzer_init(buzzer_param_t *me, buzzer_t *bz)
{
  CHECK_ERR((me != NULL && bz != NULL), BUZZER_ERR_PARAM);
  CHECK_ERR((bz->set_pwm != NULL && bz->start != NULL && bz->stop != NULL), BUZZER_ERR_PARAM);
  me->bz             = *bz;
  me->volume_percent = 50;
  me->is_inited      = 1;
  return BUZZER_OK;
}

buzzer_err_t buzzer_set_volume(buzzer_param_t *me, uint8_t volume_percent)
{
  CHECK_ERR((me != NULL && me->is_inited == 1), BUZZER_ERR_PARAM);
  if (volume_percent > 100)
    volume_percent = 100;
  me->volume_percent = volume_percent;
  return BUZZER_OK;
}

buzzer_err_t buzzer_tone(buzzer_param_t *me, uint32_t freq_hz)
{
  CHECK_ERR((me != NULL && me->is_inited == 1), BUZZER_ERR_PARAM);
  if (freq_hz == 0 || me->volume_percent == 0)
  {
    me->bz.stop();
    return BUZZER_OK;
  }
  if (!me->bz.set_pwm(freq_hz, me->volume_percent))
    return BUZZER_ERR;
  if (!me->bz.start())
    return BUZZER_ERR;
  return BUZZER_OK;
}

buzzer_err_t buzzer_off(buzzer_param_t *me)
{
  CHECK_ERR((me != NULL && me->is_inited == 1), BUZZER_ERR_PARAM);
  me->bz.stop();
  return BUZZER_OK;
}

/* Private definitions ----------------------------------------------- */
/* End of file -------------------------------------------------------- */

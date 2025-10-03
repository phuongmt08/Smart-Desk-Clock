/**
 * @file       srv_task_scheduler.h
 * @copyright  Copyright (C) 2019 ITRVN.
 * @license    This project is released under the Fiot License.
 * @version    0.1.0
 * @date       2025-08-26
 * @author     Phuong Mai
 *
 * @brief      System Services Task Scheduler using TIM3 interrupt.
 */
/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __SRV_TASK_SCHEDULER_H
#define __SRV_TASK_SCHEDULER_H
/* Includes ----------------------------------------------------------- */

#include <stdbool.h>
#include <stdint.h>
/* Public defines ----------------------------------------------------- */
/* Public enumerate/structure ----------------------------------------- */

/* Error codes */
typedef enum
{
  SRV_TASK_SCHEDULER_OK = 0,
  SRV_TASK_SCHEDULER_ERR,
  SRV_TASK_SCHEDULER_ERR_PARAM
} srv_task_scheduler_err_t;
typedef void (*srv_task_scheduler_cb_t)(void *arg);

/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */
/* Public function prototypes ----------------------------------------- */

srv_task_scheduler_err_t srv_task_scheduler_init(uint32_t tick_ms);
srv_task_scheduler_err_t srv_task_scheduler_process(void);

int srv_task_scheduler_task_add(srv_task_scheduler_cb_t cb, void *arg, uint32_t period_ms, uint32_t delay_ms);

srv_task_scheduler_err_t srv_task_scheduler_task_del(int id);
srv_task_scheduler_err_t srv_task_scheduler_task_start(int id);
srv_task_scheduler_err_t srv_task_scheduler_task_stop(int id);
srv_task_scheduler_err_t srv_task_scheduler_task_reset(int id);
srv_task_scheduler_err_t srv_task_scheduler_task_set_period(int id, uint32_t period_ms);
srv_task_scheduler_err_t srv_task_scheduler_task_run_now(int id);
bool                     srv_task_scheduler_task_is_running(int id);
#endif  //__SRV_TASK_SCHEDULER_H

/* End of file -------------------------------------------------------- */

/**
 * @file       srv_task_scheduler.c
 * @copyright  Copyright (C) 2019 ITRVN.
 * @license    This project is released under the Fiot License.
 * @version    0.1.0
 * @date       2025-08-26
 * @author     Phuong Mai
 *
 * @brief      System Services Task Scheduler using TIM3 interrupt.
 *             Provides periodic task scheduling with start, stop, reset and run-now control.
 */
/* Includes ----------------------------------------------------------- */

#include "srv_task_scheduler.h"

#include "tim.h"
/* Private defines ---------------------------------------------------- */
#define SRV_TASK_SCHEDULER_MAX_TASKS 8
/* Private enumerate/structure ---------------------------------------- */
typedef struct
{
  srv_task_scheduler_cb_t cb;
  void                   *arg;
  uint32_t                period_ms;
  uint32_t                next_ms;
  uint8_t                 used;
  uint8_t                 running;
} srv_task_scheduler_task_t;
/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
extern TIM_HandleTypeDef htim3;
/* Private variables -------------------------------------------------- */

static volatile uint32_t         s_tick_ms   = 1;
static volatile uint32_t         s_now_ms    = 0;
static volatile uint8_t          s_pend_tick = 0;
static srv_task_scheduler_task_t s_tasks[SRV_TASK_SCHEDULER_MAX_TASKS];
/* Private function prototypes ---------------------------------------- */

static void srv_task_scheduler_on_tick_isr(void);
/* Function definitions ----------------------------------------------- */

srv_task_scheduler_err_t srv_task_scheduler_init(uint32_t tick_ms)
{
  if (tick_ms == 0u)
    return SRV_TASK_SCHEDULER_ERR_PARAM;

  s_tick_ms   = tick_ms;
  s_now_ms    = 0;
  s_pend_tick = 0;

  for (int i = 0; i < SRV_TASK_SCHEDULER_MAX_TASKS; ++i)
  {
    s_tasks[i].used      = 0;
    s_tasks[i].running   = 0;
    s_tasks[i].cb        = NULL;
    s_tasks[i].arg       = NULL;
    s_tasks[i].period_ms = 0;
    s_tasks[i].next_ms   = 0;
  }

  if (HAL_TIM_Base_Start_IT(&htim3) != HAL_OK)
    return SRV_TASK_SCHEDULER_ERR;

  return SRV_TASK_SCHEDULER_OK;
}

int srv_task_scheduler_task_add(srv_task_scheduler_cb_t cb, void *arg, uint32_t period_ms, uint32_t delay_ms)
{
  if (cb == NULL || period_ms == 0u)
    return -1;

  for (int i = 0; i < SRV_TASK_SCHEDULER_MAX_TASKS; ++i)
  {
    if (!s_tasks[i].used)
    {
      s_tasks[i].used      = 1;
      s_tasks[i].running   = 0;
      s_tasks[i].cb        = cb;
      s_tasks[i].arg       = arg;
      s_tasks[i].period_ms = period_ms;
      s_tasks[i].next_ms   = s_now_ms + delay_ms;
      return i;
    }
  }
  return -1; /* full */
}

srv_task_scheduler_err_t srv_task_scheduler_task_del(int id)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return SRV_TASK_SCHEDULER_ERR_PARAM;
  if (!s_tasks[id].used)
    return SRV_TASK_SCHEDULER_ERR;

  s_tasks[id].used      = 0;
  s_tasks[id].running   = 0;
  s_tasks[id].cb        = NULL;
  s_tasks[id].arg       = NULL;
  s_tasks[id].period_ms = 0;
  s_tasks[id].next_ms   = 0;
  return SRV_TASK_SCHEDULER_OK;
}

srv_task_scheduler_err_t srv_task_scheduler_task_start(int id)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return SRV_TASK_SCHEDULER_ERR_PARAM;
  if (!s_tasks[id].used)
    return SRV_TASK_SCHEDULER_ERR;

  s_tasks[id].running = 1;
  return SRV_TASK_SCHEDULER_OK;
}

srv_task_scheduler_err_t srv_task_scheduler_task_stop(int id)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return SRV_TASK_SCHEDULER_ERR_PARAM;
  if (!s_tasks[id].used)
    return SRV_TASK_SCHEDULER_ERR;

  s_tasks[id].running = 0;
  return SRV_TASK_SCHEDULER_OK;
}

srv_task_scheduler_err_t srv_task_scheduler_task_reset(int id)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return SRV_TASK_SCHEDULER_ERR_PARAM;
  if (!s_tasks[id].used)
    return SRV_TASK_SCHEDULER_ERR;

  s_tasks[id].next_ms = s_now_ms;
  return SRV_TASK_SCHEDULER_OK;
}

srv_task_scheduler_err_t srv_task_scheduler_task_set_period(int id, uint32_t period_ms)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return SRV_TASK_SCHEDULER_ERR_PARAM;
  if (!s_tasks[id].used)
    return SRV_TASK_SCHEDULER_ERR;
  if (period_ms == 0u)
    return SRV_TASK_SCHEDULER_ERR_PARAM;

  s_tasks[id].period_ms = period_ms;
  return SRV_TASK_SCHEDULER_OK;
}

srv_task_scheduler_err_t srv_task_scheduler_task_run_now(int id)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return SRV_TASK_SCHEDULER_ERR_PARAM;
  if (!s_tasks[id].used)
    return SRV_TASK_SCHEDULER_ERR;

  s_tasks[id].next_ms = s_now_ms;
  return SRV_TASK_SCHEDULER_OK;
}

bool srv_task_scheduler_task_is_running(int id)
{
  if (id < 0 || id >= SRV_TASK_SCHEDULER_MAX_TASKS)
    return false;
  return s_tasks[id].used && s_tasks[id].running;
}

srv_task_scheduler_err_t srv_task_scheduler_process(void)
{
  if (!s_pend_tick)
    return SRV_TASK_SCHEDULER_OK;

  s_pend_tick = 0;

  for (int i = 0; i < SRV_TASK_SCHEDULER_MAX_TASKS; ++i)
  {
    if (!s_tasks[i].used || !s_tasks[i].running)
      continue;

    while ((int32_t) (s_now_ms - s_tasks[i].next_ms) >= 0)
    {
      if (!s_tasks[i].cb)
        return SRV_TASK_SCHEDULER_ERR;

      s_tasks[i].cb(s_tasks[i].arg);
      s_tasks[i].next_ms += s_tasks[i].period_ms;
    }
  }

  return SRV_TASK_SCHEDULER_OK;
}

/* Callback definitions ----------------------------------------------- */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM3)
  {
    srv_task_scheduler_on_tick_isr();
  }
}

/* Private definitions ----------------------------------------------- */

static void srv_task_scheduler_on_tick_isr(void)
{
  s_now_ms += s_tick_ms;
  s_pend_tick = 1u; /* Notification of new ticks */
}
/* End of file -------------------------------------------------------- */

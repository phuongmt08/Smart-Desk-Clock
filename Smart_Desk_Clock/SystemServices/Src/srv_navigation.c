/**
 * @file       srv_navigation.c
 * @copyright  Copyright (C) 2019 ITRVN.
 * @license    Fiot License.
 * @version    1.0.3
 * @date       2025-08-28
 * @author     Phuong Mai
 * @brief      Navigation state machine and UI event handling
 */
/* Includes ----------------------------------------------------------- */
#include "srv_navigation.h"

#include "bsp_delay.h"
#include "bsp_notify.h"
#include "bsp_rtc.h"
#include "bsp_touch.h"

#include <stdbool.h>
#include <stdint.h>

/* Private macros ----------------------------------------------------- */

#define MENU_ITEM_COUNT               6u
#define COUNTDOWN_ITEM_COUNT          4u
#define SRV_HOME_SUBSTATES_ITEM_COUNT 5u
#define TIME_ITEM_COUNT               3u
#define INDEX_ITEM_COUNT              6u
#define GRAPH_ITEM_COUNT              2u
#define SETTING_ITEM_COUNT            6u
#define PONG_ITEM_COUNT               2u
#define PONG_NAV_ITEM_COUNT           10u
#define ALARM_OFFSET                  1u /* offset for '+' add-alarm item */

#define SRV_NAV_SET(ctx, member, value) \
  do                                    \
  {                                     \
    if ((ctx)->member != (value))       \
    {                                   \
      (ctx)->member         = (value);  \
      (ctx)->screen_changed = 1u;       \
    }                                   \
  } while (0)
#define ARR_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* Private enumerate/structure ---------------------------------------- */
/* local copies for input events/keys (kept private to this module) */
typedef enum
{
  SRV_NAV_EVENT_NONE = 0,
  SRV_NAV_EVENT_SINGLE_CLICK,
  SRV_NAV_EVENT_DOUBLE_CLICK,
  SRV_NAV_EVENT_HOLD,
  SRV_NAV_EVENT_SLEEP
} srv_nav_event_t;

typedef enum
{
  SRV_NAV_KEY_NONE   = 0,
  SRV_NAV_KEY_OPTION = 1,
  SRV_NAV_KEY_UP     = 2,
  SRV_NAV_KEY_IGNORE = 3,
  SRV_NAV_KEY_BACK   = 4,
  SRV_NAV_KEY_LEFT   = 5,
  SRV_NAV_KEY_DOWN   = 6,
  SRV_NAV_KEY_RIGHT  = 7,
  SRV_NAV_KEY_ENTER  = 8,
} srv_nav_key_t;
typedef void (*nav_handler_t)(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);

/* Public variables --------------------------------------------------- */
extern volatile uint8_t touch_awake;
/* Private variables -------------------------------------------------- */

static srv_date_time_setting_t setting_countdown_time = { 0, 0, 0, 0, 0, 0 };
static srv_date_time_setting_t setting_clock          = { 0, 0, 0, 0, 0, 0 };
static srv_date_time_setting_t setting_alarm          = { 0, 0, 0, 0, 0, 0 };
static uint8_t                 setting_alarm_count    = 0u;
static bool                    setting_ringtone_flag  = false;
static uint8_t                 start_resume_flag      = 0u; /* 0: stopped, 1: running */
static inline void             srv_nav_set_func(srv_nav_context_t *ctx, uint8_t v);
static bool                    ready_to_countdown = false; /* true after CONFIRM_TIME, enables run/controls */
static uint8_t                 pong_game_mode     = 0u;    /* 0:1P, 1:2P */

/* Private function prototypes ---------------------------------------- */
static void nav_handle_home(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_alarm(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_menu(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_index_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_graph_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_setting_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_pong_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);

/* Utility functions */
static inline void nav_bump_index(srv_nav_context_t *nav, uint8_t *index, uint8_t count, int8_t delta);
static inline void
nav_adjust_time_value(srv_nav_context_t *nav, uint8_t *value_ptr, uint8_t max_val, int8_t delta);
static inline void nav_step_clamp(srv_nav_context_t *nav, uint8_t *v, uint8_t min, uint8_t max, int8_t d);
/* Sub-handlers for complex functions */
static void nav_handle_home_time_setting(srv_nav_context_t *nav,
                                         srv_nav_key_t      key,
                                         bool              *ready_to_set,
                                         srv_nav_event_t    ev);
static void nav_handle_alarm_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_countdown_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);
static void nav_handle_stopwatch_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key);

/* Function definitions ----------------------------------------------- */

void srv_navigation_init(srv_nav_context_t *nav)
{
  bsp_delay_init();
  bsp_touch_init();

  nav->screen    = SRV_NAV_SCREEN_HOME;
  nav->home_sub  = SRV_HOME_SUBSTATES_IDLE;
  nav->alarm_sub = SRV_NAV_ALARM_MENU;

  nav->func_sub.alarm     = SRV_ALARM_FUNCTION_IDLE;
  nav->func_sub.stopwatch = SRV_STOPWATCH_FUNCTION_IDLE;
  nav->func_sub.countdown = SRV_COUNTDOWN_FUNCTION_IDLE;

  nav->menu_index     = 0u;
  nav->func_index     = 0u;
  nav->func_sup_index = 0u;
  nav->home_index     = 0u;

  nav->screen_changed = 1u;
}
void srv_navigation_reset(srv_nav_context_t *nav)
{
  nav->screen    = SRV_NAV_SCREEN_HOME;
  nav->home_sub  = SRV_HOME_SUBSTATES_IDLE;
  nav->alarm_sub = SRV_NAV_ALARM_MENU;

  nav->func_sub.alarm = SRV_ALARM_FUNCTION_IDLE;
  nav->menu_index     = 0u;
  nav->func_index     = 0u;
  nav->func_sup_index = 0u;
  nav->home_index     = 0u;

  nav->screen_changed = 1u;
  ready_to_countdown  = false;
}
void srv_navigation_update(srv_nav_context_t *nav)
{
  /* Sleep gate */
  if (!touch_awake)
    return;

  /* Read input event; go to sleep if requested */
  const srv_nav_event_t ev = (srv_nav_event_t) bsp_touch_event();
  if (ev == SRV_NAV_EVENT_SLEEP)
  {
    touch_awake = 0u;
    return;
  }
  /* Read key (press→release semantics from BSP) */
  const srv_nav_key_t key = (srv_nav_key_t) bsp_touch_get_pressed_key_release();

  static const nav_handler_t screen_handlers[] = {
    [SRV_NAV_SCREEN_HOME]      = nav_handle_home,
    [SRV_NAV_SCREEN_MENU]      = nav_handle_menu,
    [SRV_NAV_SCREEN_FUNC_MENU] = nav_handle_func, /* delegates to s_func_handlers */
    [SRV_NAV_SCREEN_ALARM]     = nav_handle_alarm,
    /* add more screens here if needed */
  };
  if (nav->screen < ARR_LEN(screen_handlers) && screen_handlers[nav->screen])
  {
    screen_handlers[nav->screen](nav, ev, key);
  }
}

/* Getter/Setter functions ------------------------------------------- */
void srv_set_countdown_time(const srv_date_time_setting_t *cd)
{
  setting_countdown_time = *cd;
}

void srv_get_countdown_time(srv_date_time_setting_t *cd)
{
  *cd = setting_countdown_time;
}

void srv_get_clock_time(srv_date_time_setting_t *clk)
{
  *clk = setting_clock;
}

void srv_set_clock_time(const srv_date_time_setting_t *clk)
{
  setting_clock = *clk;
}

void srv_get_alarm_time(srv_date_time_setting_t *alarm)
{
  *alarm = setting_alarm;
}

void srv_set_alarm_time(const srv_date_time_setting_t *alarm)
{
  setting_alarm = *alarm;
}

void srv_set_alarm_count(uint8_t cnt)
{
  setting_alarm_count = cnt;
}

uint8_t srv_get_alarm_count(void)
{
  return setting_alarm_count;
}

bool srv_setting_ringstone(void)
{
  return setting_ringtone_flag;
}
bool srv_nav_pong_is_two_players(void)
{
  return pong_game_mode == 1u;
}

/* Private function implementations ----------------------------------- */

static void nav_handle_alarm(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (ev != SRV_NAV_EVENT_SINGLE_CLICK)
    return;

  if (key == SRV_NAV_KEY_IGNORE)
  {
    srv_nav_set_func(nav, SRV_ALARM_FUNCTION_SNOOZE);
  }
  else if (key == SRV_NAV_KEY_OPTION)
  {
    srv_nav_set_func(nav, SRV_ALARM_FUNCTION_DISMISS);
  }
}

static void nav_handle_home(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  static bool ready_to_set = false;

  if (ready_to_set)
  {
    nav_handle_home_time_setting(nav, key, &ready_to_set, ev);
  }
  else if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_OPTION: SRV_NAV_SET(nav, home_sub, SRV_HOME_SUBSTATES_OPTION_12_24); break;
    case SRV_NAV_KEY_UP:
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
      nav->menu_index = 5u;
      break;
    case SRV_NAV_KEY_DOWN:
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
      nav->menu_index = 0u;
      break;
    default: break;
    }
  }
  else if (ev == SRV_NAV_EVENT_HOLD && key == SRV_NAV_KEY_OPTION)
  {
    SRV_NAV_SET(nav, home_sub, SRV_HOME_SUBSTATES_SETTING_TIME);
    ready_to_set = true;
  }
}

static void nav_handle_menu(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_UP: nav_bump_index(nav, &nav->menu_index, MENU_ITEM_COUNT, -1); break;
    case SRV_NAV_KEY_DOWN: nav_bump_index(nav, &nav->menu_index, MENU_ITEM_COUNT, +1); break;
    case SRV_NAV_KEY_BACK: SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_HOME); break;
    case SRV_NAV_KEY_ENTER:
      switch (nav->menu_index)
      {
      case SRV_FUNCTION_SCREEN_ALARM: srv_nav_set_func(nav, SRV_ALARM_FUNCTION_IDLE); break;
      case SRV_FUNCTION_SCREEN_STOPWATCH: srv_nav_set_func(nav, SRV_STOPWATCH_FUNCTION_IDLE); break;
      case SRV_FUNCTION_SCREEN_COUNTDOWN: srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_IDLE); break;
      case SRV_FUNCTION_SCREEN_INDEX: srv_nav_set_func(nav, SRV_INDEX_FUNCTION_HUMI_TEMP_C); break;
      case SRV_FUNCTION_SCREEN_SETTING: srv_nav_set_func(nav, SRV_SETTING_FUNCTION_IDLE); break;

      default: break;
      }
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_FUNC_MENU);
      break;
    default: break;
    }
    return;
  }
  if (ev == SRV_NAV_EVENT_DOUBLE_CLICK)
  {
    if ((nav->menu_index == SRV_FUNCTION_SCREEN_SETTING && key == SRV_NAV_KEY_DOWN)
        || (nav->menu_index == SRV_FUNCTION_SCREEN_ALARM && key == SRV_NAV_KEY_UP))
    {
      /* Go straight to PONG function menu (idle -> user chooses 1P/2P) */
      nav->menu_index = SRV_FUNCTION_SCREEN_PONG;
      srv_nav_set_func(nav, SRV_PONG_FUNCTION_IDLE);
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_FUNC_MENU);
      return;
    }
  }
}

static void nav_handle_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  static const nav_handler_t func_handlers[] = {
    [SRV_FUNCTION_SCREEN_ALARM]     = nav_handle_alarm_func,
    [SRV_FUNCTION_SCREEN_COUNTDOWN] = nav_handle_countdown_func,
    [SRV_FUNCTION_SCREEN_STOPWATCH] = nav_handle_stopwatch_func,
    [SRV_FUNCTION_SCREEN_INDEX]     = nav_handle_index_func,
    [SRV_FUNCTION_SCREEN_GRAPH]     = nav_handle_graph_func,
    [SRV_FUNCTION_SCREEN_SETTING]   = nav_handle_setting_func,
    [SRV_FUNCTION_SCREEN_PONG]      = nav_handle_pong_func,
  };
  /* Guard invalid indices or unimplemented entries */
  if (nav->menu_index < ARR_LEN(func_handlers) && func_handlers[nav->menu_index])
  {
    func_handlers[nav->menu_index](nav, ev, key);
  }
}
/* Sub-handlers for complex functions -------------------------------- */

static void nav_handle_home_time_setting(srv_nav_context_t *nav,
                                         srv_nav_key_t      key,
                                         bool              *ready_to_set,
                                         srv_nav_event_t    ev)
{
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_LEFT: nav_bump_index(nav, &nav->home_index, SRV_HOME_SUBSTATES_ITEM_COUNT, -1); break;
    case SRV_NAV_KEY_RIGHT: nav_bump_index(nav, &nav->home_index, SRV_HOME_SUBSTATES_ITEM_COUNT, +1); break;
    case SRV_NAV_KEY_UP:
    case SRV_NAV_KEY_DOWN:
    {
      int8_t delta = (key == SRV_NAV_KEY_UP) ? +1 : -1;
      switch (nav->home_index)
      {
      case 0: nav_adjust_time_value(nav, &setting_clock.hours, 24, delta); break;
      case 1: nav_adjust_time_value(nav, &setting_clock.minutes, 60, delta); break;
      case 2: nav_adjust_time_value(nav, &setting_clock.year, 30, delta); break;
      case 3: nav_adjust_time_value(nav, &setting_clock.month, 12, delta); break;
      case 4:
      {
        uint8_t max_days = bsp_rtc_get_days_in_month(setting_clock.year, setting_clock.month);
        nav_adjust_time_value(nav, &setting_clock.day, max_days, delta);
        break;
      }
      default: break;
      }
      break;
    }
    case SRV_NAV_KEY_BACK:
      SRV_NAV_SET(nav, home_sub, SRV_HOME_SUBSTATES_GOBACK);
      *ready_to_set = false;
      break;
    case SRV_NAV_KEY_ENTER:
      SRV_NAV_SET(nav, home_sub, SRV_HOME_SUBSTATES_CONFIRM_TIME);
      *ready_to_set = false;
      break;
    default: break;
    }
    return;
  }

  if (ev == SRV_NAV_EVENT_DOUBLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_UP:
    case SRV_NAV_KEY_DOWN:
    {
      int8_t delta = (key == SRV_NAV_KEY_UP) ? +10 : -10;
      switch (nav->home_index)
      {
      case 0: nav_adjust_time_value(nav, &setting_clock.hours, 24, delta); break;
      case 1: nav_adjust_time_value(nav, &setting_clock.minutes, 60, delta); break;
      case 2: nav_adjust_time_value(nav, &setting_clock.year, 30, delta); break;
      case 3: nav_adjust_time_value(nav, &setting_clock.month, 12, delta); break;
      case 4:
      {
        uint8_t max_days = bsp_rtc_get_days_in_month(setting_clock.year, setting_clock.month);
        nav_adjust_time_value(nav, &setting_clock.day, max_days, delta);
        break;
      }
      default: break;
      }
      break;
    }
    default: break;
    }
  }
}

static void nav_handle_alarm_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (nav->alarm_sub)
    {
    case SRV_NAV_ALARM_SETTINGS_TIME:
      switch (key)
      {
      case SRV_NAV_KEY_UP:
      case SRV_NAV_KEY_DOWN:
      {
        int8_t delta = (key == SRV_NAV_KEY_UP) ? +1 : -1;
        switch (nav->func_sup_index)
        {
        case 0: nav_adjust_time_value(nav, &setting_alarm.hours, 24, delta); break;
        case 1: nav_adjust_time_value(nav, &setting_alarm.minutes, 60, delta); break;
        default: break;
        }
        break;
      }
      case SRV_NAV_KEY_LEFT: nav_bump_index(nav, &nav->func_sup_index, 2, -1); break;
      case SRV_NAV_KEY_RIGHT: nav_bump_index(nav, &nav->func_sup_index, 2, +1); break;
      case SRV_NAV_KEY_ENTER: SRV_NAV_SET(nav, alarm_sub, SRV_NAV_ALARM_SETTINGS); break;
      default: break;
      }
      break;

    case SRV_NAV_ALARM_SETTINGS:
      switch (key)
      {
      case SRV_NAV_KEY_OPTION:
        setting_ringtone_flag ^= 1u;
        nav->screen_changed = 1u;
        break;
      case SRV_NAV_KEY_LEFT:
        if (setting_ringtone_flag)
        {
          srv_nav_set_func(nav, SRV_ALARM_FUNCTION_SELECT_RINGSTONE);
        }
        break;
      case SRV_NAV_KEY_ENTER: SRV_NAV_SET(nav, alarm_sub, SRV_NAV_ALARM_SETTINGS_TIME); break;
      case SRV_NAV_KEY_BACK:
        nav->func_sup_index = 0;
        //        setting_alarm.hours   = 0;
        //        setting_alarm.minutes = 0;
        srv_nav_set_func(nav, SRV_ALARM_FUNCTION_SAVE);
        SRV_NAV_SET(nav, alarm_sub, SRV_NAV_ALARM_MENU);
        break;
      default: break;
      }
      break;

    case SRV_NAV_ALARM_MENU:
      switch (key)
      {
      case SRV_NAV_KEY_BACK:
        nav->func_index = 0;
        SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
        srv_nav_set_func(nav, SRV_ALARM_FUNCTION_CONFIRM_TIME);
        break;
      case SRV_NAV_KEY_UP:
        nav_bump_index(nav, &nav->func_index, (uint8_t) (setting_alarm_count + ALARM_OFFSET), -1);
        break;
      case SRV_NAV_KEY_DOWN:
        nav_bump_index(nav, &nav->func_index, (uint8_t) (setting_alarm_count + ALARM_OFFSET), +1);
        break;
      case SRV_NAV_KEY_ENTER:
        if (nav->func_index == setting_alarm_count)
        {
          SRV_NAV_SET(nav, alarm_sub, SRV_NAV_ALARM_SETTINGS);
        }
        break;
      default: break;
      }
      break;
    default: break;
    }
  }
  else if (ev == SRV_NAV_EVENT_DOUBLE_CLICK && nav->alarm_sub == SRV_NAV_ALARM_SETTINGS_TIME)
  {
    switch (key)
    {
    case SRV_NAV_KEY_UP:
    case SRV_NAV_KEY_DOWN:
    {
      int8_t delta = (key == SRV_NAV_KEY_UP) ? +10 : -10;
      switch (nav->func_sup_index)
      {
      case 0: nav_adjust_time_value(nav, &setting_alarm.hours, 24, delta); break;
      case 1: nav_adjust_time_value(nav, &setting_alarm.minutes, 60, delta); break;
      default: break;
      }
      break;
    }
    default: break;
    }
  }
  else if (ev == SRV_NAV_EVENT_HOLD)
  {
    switch (nav->alarm_sub)
    {
    case SRV_NAV_ALARM_MENU:
      if (key == SRV_NAV_KEY_OPTION)
      {
        srv_nav_set_func(nav, SRV_ALARM_FUNCTION_TOGGLE);
      }
      else if (key == SRV_NAV_KEY_ENTER && nav->func_index < setting_alarm_count)
      {
        SRV_NAV_SET(nav, alarm_sub, SRV_NAV_ALARM_SETTINGS);
        srv_nav_set_func(nav, SRV_ALARM_FUNCTION_CUSTOM);
      }
      else if (key == SRV_NAV_KEY_IGNORE && nav->func_index < setting_alarm_count)
      {
        srv_nav_set_func(nav, SRV_ALARM_FUNCTION_DELETE);
      }
      break;
    case SRV_NAV_ALARM_SETTINGS:
      if (key == SRV_NAV_KEY_BACK)
      {
        srv_nav_set_func(nav, SRV_ALARM_FUNCTION_NOSAVE);
        SRV_NAV_SET(nav, alarm_sub, SRV_NAV_ALARM_MENU);
        setting_alarm.hours   = 0u;
        setting_alarm.minutes = 0u;
      }
      break;
    default: break;
    }
  }
}

static void nav_handle_countdown_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  /* 1) CUSTOM input flow: edit hours/minutes/seconds */
  if (nav->func_sub.countdown == SRV_COUNTDOWN_FUNCTION_CUSTOM)
  {
    if (ev == SRV_NAV_EVENT_DOUBLE_CLICK)
    {
      if (key == SRV_NAV_KEY_UP || key == SRV_NAV_KEY_DOWN)
      {
        int8_t delta = (key == SRV_NAV_KEY_UP) ? +10 : -10;
        switch (nav->func_sup_index)
        {
        case 0: nav_adjust_time_value(nav, &setting_countdown_time.hours, 100, delta); break;
        case 1: nav_adjust_time_value(nav, &setting_countdown_time.minutes, 60, delta); break;
        case 2: nav_adjust_time_value(nav, &setting_countdown_time.seconds, 60, delta); break;
        default: break;
        }
      }
      return;
    }
    else if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
    {
      switch (key)
      {
      case SRV_NAV_KEY_BACK:
        /* Cancel custom editing and return to IDLE with cleared buffer */
        nav->func_sup_index            = 0u;
        setting_countdown_time.hours   = 0u;
        setting_countdown_time.minutes = 0u;
        setting_countdown_time.seconds = 0u;
        srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_IDLE);
        break;

      case SRV_NAV_KEY_ENTER:
        /* Accept only if total time > 0 */
        if ((setting_countdown_time.hours + setting_countdown_time.minutes + setting_countdown_time.seconds)
            > 0u)
        {
          srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_CONFIRM_TIME);
        }
        break;

      case SRV_NAV_KEY_RIGHT:
        /* Move field cursor right: H → M → S */
        nav_bump_index(nav, &nav->func_sup_index, TIME_ITEM_COUNT, +1);
        break;

      case SRV_NAV_KEY_LEFT:
        /* Move field cursor left: S → M → H */
        nav_bump_index(nav, &nav->func_sup_index, TIME_ITEM_COUNT, -1);
        break;

      case SRV_NAV_KEY_UP:
        /* Increment selected field; hours capped at 99 for long countdowns */
        switch (nav->func_sup_index)
        {
        case 0: nav_adjust_time_value(nav, &setting_countdown_time.hours, 100, +1); break;
        case 1: nav_adjust_time_value(nav, &setting_countdown_time.minutes, 60, +1); break;
        case 2: nav_adjust_time_value(nav, &setting_countdown_time.seconds, 60, +1); break;
        default: break;
        }
        break;

      case SRV_NAV_KEY_DOWN:
        /* Decrement selected field */
        switch (nav->func_sup_index)
        {
        case 0: nav_adjust_time_value(nav, &setting_countdown_time.hours, 100, -1); break;
        case 1: nav_adjust_time_value(nav, &setting_countdown_time.minutes, 60, -1); break;
        case 2: nav_adjust_time_value(nav, &setting_countdown_time.seconds, 60, -1); break;
        default: break;
        }
        break;

      default: break;
      }
    }
  }
  /* 2) READY state: time confirmed, provide run controls */
  else if (ready_to_countdown)
  {
    if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
    {
      if (key == SRV_NAV_KEY_OPTION)
      {
        if (start_resume_flag == 0u)
        {
          /* Transition from stopped → START; now running */
          srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_START);
          start_resume_flag = 1u;
        }
        else
        {
          /* Transition paused → RESUME; remain running */
          srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_RESUME);
          start_resume_flag = 0u; /* keep running state */
        }
      }
      else if (key == SRV_NAV_KEY_BACK && start_resume_flag == 0u)
      {
        /* Exit back only when stopped; clear buffers and flags */
        srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_GOBACK);
        nav->func_sup_index            = 0u;
        setting_countdown_time.hours   = 0u;
        setting_countdown_time.minutes = 0u;
        setting_countdown_time.seconds = 0u;
        start_resume_flag              = 0u;
        ready_to_countdown             = false;
      }
    }
    else if (ev == SRV_NAV_EVENT_HOLD && key == SRV_NAV_KEY_OPTION)
    {
      /* Long press OPTION → RESET to initial value and stop */
      srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_RESET);
      start_resume_flag = 0u;
    }
  }
  /* 3) Idle in Countdown menu: navigate list and choose action */
  else if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_BACK:
      /* Return to main menu */
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
      break;

    case SRV_NAV_KEY_UP:
      /* Navigate preset list upward */
      nav_bump_index(nav, &nav->func_index, COUNTDOWN_ITEM_COUNT, -1);
      break;

    case SRV_NAV_KEY_DOWN:
      /* Navigate preset list downward */
      nav_bump_index(nav, &nav->func_index, COUNTDOWN_ITEM_COUNT, +1);
      break;

    case SRV_NAV_KEY_ENTER:
      /* Index 0 → CUSTOM editor; others → confirm preset time */
      if (nav->func_index == 0u)
      {
        srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_CUSTOM);
      }
      else
      {
        srv_nav_set_func(nav, SRV_COUNTDOWN_FUNCTION_CONFIRM_TIME);
      }
      break;

    default: break;
    }
  }

  /* Latch READY after time is confirmed */
  if (nav->func_sub.countdown == SRV_COUNTDOWN_FUNCTION_CONFIRM_TIME)
  {
    ready_to_countdown = true;
  }
}
static void nav_handle_stopwatch_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    if (key == SRV_NAV_KEY_OPTION)
    {
      if (start_resume_flag == 0u)
      {
        srv_nav_set_func(nav, SRV_STOPWATCH_FUNCTION_START);
        start_resume_flag = 1u;
      }
      else
      {
        srv_nav_set_func(nav, SRV_STOPWATCH_FUNCTION_RESUME);
        start_resume_flag = 0u;
      }
    }
    else if (key == SRV_NAV_KEY_BACK && start_resume_flag == 0u)
    {
      start_resume_flag = 0u;
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
      srv_nav_set_func(nav, SRV_STOPWATCH_FUNCTION_GOBACK);
    }
  }
  else if (ev == SRV_NAV_EVENT_HOLD && key == SRV_NAV_KEY_OPTION)
  {
    srv_nav_set_func(nav, SRV_STOPWATCH_FUNCTION_RESET);
    start_resume_flag = 0u;
  }
}
static void nav_handle_index_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (nav->menu_index != SRV_FUNCTION_SCREEN_INDEX || ev != SRV_NAV_EVENT_SINGLE_CLICK)
    return;

  switch (key)
  {
  case SRV_NAV_KEY_OPTION:
    if (nav->func_sub.index == SRV_INDEX_FUNCTION_HUMI_TEMP_C)
    {
      srv_nav_set_func(nav, SRV_INDEX_FUNCTION_HUMI_TEMP_F);
      nav->screen_changed = 1u;
    }
    else if (nav->func_sub.index == SRV_INDEX_FUNCTION_HUMI_TEMP_F)
    {
      srv_nav_set_func(nav, SRV_INDEX_FUNCTION_HUMI_TEMP_C);
      nav->screen_changed = 1u;
    }
    break;

  case SRV_NAV_KEY_ENTER:
    if (nav->func_sub.index == SRV_INDEX_FUNCTION_DUST_AQI)
    {
      srv_nav_set_func(nav, SRV_INDEX_FUNCTION_HUMI_TEMP_C);
    }
    else
    {
      srv_nav_set_func(nav, SRV_INDEX_FUNCTION_DUST_AQI);
    }
    nav->screen_changed = 1u;
    break;

  case SRV_NAV_KEY_BACK:
    srv_nav_set_func(nav, SRV_INDEX_FUNCTION_HUMI_TEMP_C);
    SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
    return;

  default: break;
  }
}
static void nav_handle_graph_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_LEFT: nav_bump_index(nav, &nav->func_index, GRAPH_ITEM_COUNT, -1); break;
    case SRV_NAV_KEY_RIGHT: nav_bump_index(nav, &nav->func_index, GRAPH_ITEM_COUNT, -1); break;
    case SRV_NAV_KEY_OPTION: srv_nav_set_func(nav, SRV_GRAPH_FUNCTION_SCOPE); break;
    case SRV_NAV_KEY_BACK: SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU); break;
    default: break;
    }
  }
}

static void nav_handle_setting_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    switch (key)
    {
    case SRV_NAV_KEY_OPTION:
      srv_nav_set_func(nav, SRV_SETTING_FUNCTION_TOGGLE);
      nav->screen_changed = 1u;
      break;
    case SRV_NAV_KEY_UP: nav_bump_index(nav, &nav->func_index, INDEX_ITEM_COUNT, -1); break;
    case SRV_NAV_KEY_DOWN: nav_bump_index(nav, &nav->func_index, INDEX_ITEM_COUNT, +1); break;
    case SRV_NAV_KEY_BACK: SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU); break;
    default: break;
    }
  }
}
static void nav_handle_pong_func(srv_nav_context_t *nav, srv_nav_event_t ev, srv_nav_key_t key)
{
  /* Menu: func_index = 0: 1P, 1: 2P. In-game: func_index=P1, func_sup_index=P2 */
  enum
  {
    PONG_MIN = 0,
    PONG_MAX = 10
  };
  static bool in_game = false;  // true after START
  /* Not in game yet: choose 1P/2P and enter */
  if (!in_game)
  {
    if (ev != SRV_NAV_EVENT_SINGLE_CLICK)
      return;
    switch (key)
    {
    case SRV_NAV_KEY_UP:
      nav_bump_index(nav, &nav->func_index, 2u, -1);
      pong_game_mode = nav->func_index; /* 0=1P, 1=2P */
      break;
    case SRV_NAV_KEY_DOWN:
      nav_bump_index(nav, &nav->func_index, 2u, +1);
      pong_game_mode = nav->func_index; /* 0=1P, 1=2P */
      break;
    case SRV_NAV_KEY_BACK:
      srv_nav_set_func(nav, SRV_PONG_FUNCTION_GOBACK);
      SRV_NAV_SET(nav, screen, SRV_NAV_SCREEN_MENU);
      nav->menu_index = 5u;
      break;
    case SRV_NAV_KEY_ENTER:
      /* latch mode and init paddles at center */
      nav->func_index     = 5u; /* P1 */
      nav->func_sup_index = 5u; /* P2 */
      srv_nav_set_func(nav, SRV_PONG_FUNCTION_ENTER_GAME);
      in_game = true;
      break;
    default: break;
    }
    return;
  }

  /* In game: handle controls */
  if (ev == SRV_NAV_EVENT_SINGLE_CLICK)
  {
    /* P1 controls (project-specific mapping): OPTION = -1, LEFT = +1
       Movement only when state == START */
    if (nav->func_sub.pong == SRV_PONG_FUNCTION_START)
    {
      switch (key)
      {
      case SRV_NAV_KEY_OPTION: nav_step_clamp(nav, &nav->func_index, PONG_MIN, PONG_MAX, -1); break;
      case SRV_NAV_KEY_LEFT: nav_step_clamp(nav, &nav->func_index, PONG_MIN, PONG_MAX, +1); break;

      /* P2 controls available only in 2P mode: IGNORE = -1, RIGHT = +1 */
      case SRV_NAV_KEY_IGNORE: nav_step_clamp(nav, &nav->func_sup_index, PONG_MIN, PONG_MAX, -1); break;
      case SRV_NAV_KEY_RIGHT: nav_step_clamp(nav, &nav->func_sup_index, PONG_MIN, PONG_MAX, +1); break;
      default: break;
      }
    }
    else if (key == SRV_NAV_KEY_ENTER && nav->func_sub.pong == SRV_PONG_FUNCTION_PAUSE)
    {
      srv_nav_set_func(nav, SRV_PONG_FUNCTION_START);
    }
  }
  else if (ev == SRV_NAV_EVENT_DOUBLE_CLICK && key == SRV_NAV_KEY_ENTER)
  {
    srv_nav_set_func(nav, SRV_PONG_FUNCTION_PAUSE);
  }
  else if (ev == SRV_NAV_EVENT_HOLD)
  {
    switch (key)
    {
    /* ENTER hold: hard restart round from center, go to START from
       PAUSE or from WIN/LOSE */
    case SRV_NAV_KEY_ENTER:
      nav->func_index     = 5u;
      nav->func_sup_index = 5u;
      srv_nav_set_func(nav, SRV_PONG_FUNCTION_START);
      nav->screen_changed = 1u;
      break;

    /* BACK hold: leave game back to Pong menu if not running */
    case SRV_NAV_KEY_BACK:
      if (nav->func_sub.pong != SRV_PONG_FUNCTION_START)
      {
        in_game = false;
        srv_nav_set_func(nav, SRV_PONG_FUNCTION_IDLE);
        nav->func_index = 0u; /* reset menu cursor */
      }
      break;

    default: break;
    }
  }
}
/* helpers ------------------------------------------------------------ */
static inline void nav_bump_index(srv_nav_context_t *nav, uint8_t *index, uint8_t count, int8_t delta)
{
  if (count == 0u || delta == 0u)
    return;

  const uint8_t old = *index;
  if (delta > 0)
  {
    *index = (uint8_t) ((*index + 1u) % count);
  }
  else
  {
    *index = (uint8_t) ((*index + count - 1u) % count);
  }

  if (*index != old)
    nav->screen_changed = 1u;
}
static inline void
nav_adjust_time_value(srv_nav_context_t *nav, uint8_t *value_ptr, uint8_t max_val, int8_t delta)
{
  if (max_val == 0u || delta == 0)
    return;

  const uint8_t old = *value_ptr;

  int8_t step = delta % (int8_t) max_val;
  if (step < 0)
    step += (int8_t) max_val;

  uint8_t newv = (uint8_t) ((*value_ptr + (uint8_t) step) % max_val);

  if (newv != old)
  {
    *value_ptr          = newv;
    nav->screen_changed = 1u;
  }
}
/* helper: clamp move by ±1 without wrap */
static inline void nav_step_clamp(srv_nav_context_t *nav, uint8_t *v, uint8_t min, uint8_t max, int8_t d)
{
  int16_t t = (int16_t) (*v) + (d < 0 ? -1 : +1);
  if (t < (int16_t) min)
    t = (int16_t) min;
  if (t > (int16_t) max)
    t = (int16_t) max;
  if ((uint8_t) t != *v)
  {
    *v                  = (uint8_t) t;
    nav->screen_changed = 1u;
  }
}
static inline void srv_nav_set_func(srv_nav_context_t *ctx, uint8_t v)
{
  switch (ctx->menu_index)
  {
  case SRV_FUNCTION_SCREEN_ALARM: SRV_NAV_SET(ctx, func_sub.alarm, v); break;
  case SRV_FUNCTION_SCREEN_STOPWATCH: SRV_NAV_SET(ctx, func_sub.stopwatch, v); break;
  case SRV_FUNCTION_SCREEN_COUNTDOWN: SRV_NAV_SET(ctx, func_sub.countdown, v); break;
  case SRV_FUNCTION_SCREEN_INDEX: SRV_NAV_SET(ctx, func_sub.index, v); break;
  case SRV_FUNCTION_SCREEN_GRAPH: SRV_NAV_SET(ctx, func_sub.graph, v); break;
  case SRV_FUNCTION_SCREEN_SETTING: SRV_NAV_SET(ctx, func_sub.setting, v); break;
  case SRV_FUNCTION_SCREEN_PONG: SRV_NAV_SET(ctx, func_sub.pong, v); break;
  default: break;
  }
}
/* End of file -------------------------------------------------------- */

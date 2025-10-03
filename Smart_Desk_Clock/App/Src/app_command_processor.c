/**
 * @file       app_command_processor.c
 * @copyright  Copyright (C) 2019 ITRVN.
 * @license    Fiot License.
 * @version    1.0.3
 * @date       2025-08-28
 * @author     Phuong Mai
 *
 * @brief      command processor: Navigation ↔ Display ↔ Tasks
 */

/* Includes ----------------------------------------------------------- */
#include "app_command_processor.h"

#include "bsp_delay.h"
#include "bsp_notify.h"
#include "bsp_rtc.h"
#include "srv_display.h"
#include "srv_graph.h"
#include "srv_navigation.h"
#include "srv_pong_game.h"
#include "srv_sensor_manager.h"
#include "srv_task_scheduler.h"
#include "srv_user_config.h"

#include <string.h>

/* Private defines ---------------------------------------------------- */
#define SNOOZE_TIME_MINUTES_DEFAULT  (2u)     /* Default snooze time in minutes */
#define IDLE_BACK_TO_MENU_TIMEOUT_MS (10000u) /* Timeout to return from menu screen */
#define IDLE_BACK_TO_FUNC_TIMEOUT_MS (30000u) /* Timeout to return from function screen */
#define MAX_ALARMS                   (8u)     /* Maximum number of alarms supported */
#define COUNTDOWN_PRESET_COUNT       (4u)     /* Number of countdown presets */
#define COUNTDOWN_PRESET_FIELDS      (3u)     /* Fields in each preset: {hour, minute, second} */

/* Private macros ----------------------------------------------------- */
#define SRV_NAV_SET_FUNC_IDLE(_nav)                                                                      \
  do                                                                                                     \
  {                                                                                                      \
    switch ((_nav)->menu_index)                                                                          \
    {                                                                                                    \
    case SRV_FUNCTION_SCREEN_ALARM: (_nav)->func_sub.alarm = SRV_ALARM_FUNCTION_IDLE; break;             \
    case SRV_FUNCTION_SCREEN_STOPWATCH: (_nav)->func_sub.stopwatch = SRV_STOPWATCH_FUNCTION_IDLE; break; \
    case SRV_FUNCTION_SCREEN_COUNTDOWN: (_nav)->func_sub.countdown = SRV_COUNTDOWN_FUNCTION_IDLE; break; \
    case SRV_FUNCTION_SCREEN_INDEX: (_nav)->func_sub.index = SRV_INDEX_FUNCTION_IDLE; break;             \
    case SRV_FUNCTION_SCREEN_GRAPH: (_nav)->func_sub.graph = SRV_GRAPH_FUNCTION_IDLE; break;             \
    case SRV_FUNCTION_SCREEN_SETTING: (_nav)->func_sub.setting = SRV_SETTING_FUNCTION_IDLE; break;       \
    default: break;                                                                                      \
    }                                                                                                    \
  } while (0)

#define APP_ARR_LEN(a) ((uint8_t) (sizeof(a) / sizeof((a)[0])))
/* Private enumerate/structure ---------------------------------------- */

/* Public variables --------------------------------------------------- */

/* Private variables -------------------------------------------------- */
static bsp_rtc_time_t          app_rtc_time; /* Current RTC time */
static bsp_rtc_date_t          app_rtc_date; /* Current RTC date */
static srv_nav_context_t       app_nav_ctx;  /* Navigation context */
static srv_sensor_manager_t    app_sensor_manager;
static srv_pong_manager_t      app_pong_manager;
static srv_user_config_t       app_user_cfg;                                 /* User configuration storage */
static srv_user_config_alarm_t app_alarms[MAX_ALARMS];                       /* List of alarms */
static uint8_t                 app_alarm_count       = 0u;                   /* Number of active alarms */
static srv_date_time_setting_t app_countdown_setting = { 0, 0, 0, 0, 0, 0 }; /* Active countdown settings */
static srv_date_time_setting_t app_clock_setting     = { 0, 0, 0, 0, 0, 0 }; /* Editable clock settings */
static srv_nav_screen_t        app_resume_screen     = SRV_NAV_SCREEN_HOME;
static uint8_t                 app_resume_menu_index = 0u;

static uint8_t  app_alarm_icon_pending    = 0u;
static uint32_t app_last_activity_ms      = 0u;    /* Timestamp of last user activity */
static bool     app_stopwatch_initialized = false; /* Stopwatch initialized flag */
static bool     app_clock_setting_active  = false; /* Clock setting edit mode flag */
static bool     app_countdown_ready       = false;
static bool     app_pong_initialized      = false;

static srv_user_config_alarm_t app_snooze_alarm_cfg = { /* Snooze alarm instance */
                                                        .status  = ALARM_OFF,
                                                        .tones   = ALARM_TONE_1,
                                                        .hours   = 0u,
                                                        .minutes = 0u
};

/* Preset countdown times (Index 0 = Custom set by user) */
static uint8_t app_countdown_presets[COUNTDOWN_PRESET_COUNT][COUNTDOWN_PRESET_FIELDS] = {
  { 0, 0, 0 }, /* Custom: empty, to be filled by user */
  { 0, 1, 0 }, /* 1 minute */
  { 0, 5, 0 }, /* 5 minutes */
  { 0, 30, 0 } /* 30 minutes */
};
static uint16_t                    app_sampling_time_options[3]      = { 2000, 5000, 10000 };
static uint16_t                    app_filter_sensitivity_options[3] = { 15, 35, 55 };
static uint8_t                     app_snooze_time_options[3]        = { 2, 5, 10 };
static srv_sensor_manager_output_t app_sensor_samples[96];
static uint32_t                    app_sensor_samples_count = 0;
srv_graph_scope_t                  app_graph_scope;
srv_graph_type_t                   app_graph_type;
/* Task IDs (used by scheduler) */
static int app_rtc_task_id        = -1; /* RTC update task */
static int app_alarm_task_id      = -1; /* Alarm checking task */
static int app_sensor_task_id     = -1; /* Sensor updating task */
static int app_graph_task_id      = -1; /* Sensor reading task */
static int app_inactivity_task_id = -1; /* User inactivity check task */
static int app_pong_task_id       = -1;

/* Private function prototypes ---------------------------------------- */
static void app_handle_screen(srv_nav_context_t *ctx); /* Dispatch handler by screen */

static void app_handle_function_countdown(srv_nav_context_t *ctx); /* Handle countdown logic */
static void app_handle_function_stopwatch(srv_nav_context_t *ctx); /* Handle stopwatch logic */
static void app_handle_function_alarm(srv_nav_context_t *ctx);     /* Handle alarm menu logic */
static void app_handle_function_index(srv_nav_context_t *ctx);     /* Handle sensor index display */
static void app_handle_function_setting(srv_nav_context_t *ctx);
static void app_handle_function_pong(srv_nav_context_t *ctx);
static void app_handle_function_graph(srv_nav_context_t *ctx);

static void app_handle_function(srv_nav_context_t *ctx); /* Handle function menu */
static void app_handle_menu(srv_nav_context_t *ctx);     /* Handle main menu */
static void app_handle_home(srv_nav_context_t *ctx);     /* Handle home screen */
static void app_handle_alarm(srv_nav_context_t *ctx);    /* Handle active alarm screen */

static void           app_task_update_graph(void *arg);
static void           app_task_update_sensor(void *arg);    /* Periodic sensor reading */
static void           app_task_rtc(void *arg);              /* Periodic RTC update */
static void           app_task_check_alarm(void *arg);      /* Periodic alarm check */
static void           app_task_check_inactivity(void *arg); /* Periodic inactivity monitor */
static void           app_task_update_pong(void *arg);
static inline uint8_t app_need_redraw_display(srv_nav_context_t *ctx); /* Check if redraw is needed */

/* Function definitions ----------------------------------------------- */
void app_command_init(void)
{
  /* Initialize RTC and read initial time/date */
  bsp_rtc_init();
  bsp_get_date(&app_rtc_date);
  bsp_get_time(&app_rtc_time);

  /* Initialize task scheduler and register periodic tasks */
  srv_task_scheduler_init(1);
  app_rtc_task_id        = srv_task_scheduler_task_add(app_task_rtc, NULL, 1000u, 0u);
  app_alarm_task_id      = srv_task_scheduler_task_add(app_task_check_alarm, NULL, 1000u, 0u);
  app_graph_task_id      = srv_task_scheduler_task_add(app_task_update_graph, NULL, 450000u, 0u);
  app_sensor_task_id     = srv_task_scheduler_task_add(app_task_update_sensor, NULL, 2000u, 0u);
  app_inactivity_task_id = srv_task_scheduler_task_add(app_task_check_inactivity, NULL, 250u, 0u);
  app_pong_task_id       = srv_task_scheduler_task_add(app_task_update_pong, NULL, 65u, 0u);

  srv_task_scheduler_task_start(app_rtc_task_id);
  srv_task_scheduler_task_start(app_graph_task_id);
  srv_task_scheduler_task_start(app_sensor_task_id);
  srv_task_scheduler_task_start(app_inactivity_task_id);
  srv_task_scheduler_task_start(app_alarm_task_id);

  /* Initialize navigation context */
  srv_navigation_init(&app_nav_ctx);

  /* Load and reset user configuration */
  srv_user_config_init(&app_user_cfg);
  srv_user_config_load(&app_user_cfg);
  //  srv_user_config_reset_defaults(&app_user_cfg);
  srv_user_config_get_alarms(&app_user_cfg, app_alarms, &app_alarm_count);

  /* Initialize buzzer notification */
  bsp_notify_init();

  srv_sensor_manager_init(&app_sensor_manager);
  srv_task_scheduler_task_set_period(app_sensor_task_id, app_user_cfg.sampling.sampling_time_ms);
  app_sensor_manager.sampling_time_ms    = app_user_cfg.sampling.sampling_time_ms;
  app_sensor_manager.sensitive_of_filter = app_user_cfg.sampling.sensitive_of_filter;
  srv_task_scheduler_task_set_period(app_graph_task_id, 30000u);
  /* Initialize display and set default mode */
  srv_display_init();
  srv_display_set_mode(app_user_cfg.display_mode);
  srv_display_init_itr();
  /* Initialize activity timestamp */
  app_last_activity_ms = HAL_GetTick();
  /* Delay for change screen */
  srv_graph_init();
}

void app_command_process(void)
{
  /* Process all scheduled tasks */
  srv_task_scheduler_process();

  /* Update navigation state based on input */
  srv_navigation_update(&app_nav_ctx);

  /* Handle current screen logic */
  app_handle_screen(&app_nav_ctx);

  /* Process buzzer notifications */
  bsp_notify_process();
}
/* Private definitions ------------------------------------------------ */
/* ----------------------------- Tasks -------------------------------- */
static void app_task_rtc(void *arg)
{
  (void) arg;
  //  if (ssd1306_is_busy())
  //    return; /* Prevent heavy I2C while panel is busy */

  if (!app_clock_setting_active)
  {
    bsp_get_time(&app_rtc_time); /* Keep ticking when not editing */
  }

  /* Trigger home redraw at each new minute when on home screen */
  if (((app_rtc_time.seconds == 0u) && (app_nav_ctx.screen == SRV_NAV_SCREEN_HOME))
      || ((app_nav_ctx.screen == SRV_NAV_SCREEN_HOME) && (app_user_cfg.clock_mode == CLOCK_MODE_ANALOG)))
  {
    app_nav_ctx.screen_changed = 1u;
  }

  /* Refresh date at midnight */
  if ((app_rtc_time.hours == 0u) && (app_rtc_time.minutes == 0u))
  {
    bsp_get_date(&app_rtc_date);
  }
}

static void app_task_check_alarm(void *arg)
{
  (void) arg;
  /* Skip check while editing alarm time or editing clock time to avoid unintended triggers */
  if (app_nav_ctx.alarm_sub == SRV_NAV_ALARM_SETTINGS_TIME && !app_clock_setting_active)
  {
    return;
  }
  /* Countdown finished beep */
  if (srv_display_countdown_finished())
  {
    bsp_notify_song(alarm_song, 90u);
  }

  /* Snooze alarm check */
  if ((app_snooze_alarm_cfg.status == ALARM_ON) && (app_rtc_time.hours == app_snooze_alarm_cfg.hours)
      && (app_rtc_time.minutes == app_snooze_alarm_cfg.minutes))
  {
    /* Remember current screen and index to return to after alarm */
    app_resume_screen     = app_nav_ctx.screen;
    app_resume_menu_index = app_nav_ctx.menu_index;

    if (app_resume_screen == SRV_NAV_SCREEN_FUNC_MENU
        && app_resume_menu_index == SRV_FUNCTION_SCREEN_STOPWATCH)
    {
      srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_PAUSE);
    }

    else if (app_resume_screen == SRV_NAV_SCREEN_FUNC_MENU
             && app_resume_menu_index == SRV_FUNCTION_SCREEN_COUNTDOWN && app_countdown_ready)
    {
      srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_PAUSE);
    }
    app_nav_ctx.screen         = SRV_NAV_SCREEN_ALARM;
    app_nav_ctx.screen_changed = 1u;
    switch (app_snooze_alarm_cfg.tones)
    {
    case ALARM_TONE_1: bsp_notify_song(alarm_song, 90); break;
    case ALARM_TONE_2: bsp_notify_song(happy_birthday, 90); break;
    case ALARM_TONE_3: bsp_notify_song(twinkle_twinkle, 90); break;
    default: break;
    }

    app_snooze_alarm_cfg.status = ALARM_OFF;
    return;
  }

  /* Normal alarms */
  for (uint8_t i = 0u; i < app_alarm_count; i++)
  {
    srv_user_config_alarm_t *a = &app_alarms[i];

    if (a->status == ALARM_ON)
    {
      if ((a->hours == app_rtc_time.hours) && (a->minutes == app_rtc_time.minutes))
      {
        app_snooze_alarm_cfg.tones = a->tones;
        a->status                  = ALARM_OFF; /* One-shot */
        app_alarm_icon_pending     = 0u;
        /* Remember current screen and index to return to after alarm */
        app_resume_screen     = app_nav_ctx.screen;
        app_resume_menu_index = app_nav_ctx.menu_index;
        srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_PAUSE);
        srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_PAUSE);
        app_nav_ctx.screen         = SRV_NAV_SCREEN_ALARM;
        app_nav_ctx.screen_changed = 1u;
        switch (a->tones)
        {
        case ALARM_TONE_1: bsp_notify_song(alarm_song, 90); break;
        case ALARM_TONE_2: bsp_notify_song(happy_birthday, 90); break;
        case ALARM_TONE_3: bsp_notify_song(twinkle_twinkle, 90); break;
        default: break;
        }
      }
    }
  }
  for (uint8_t i = 0u; (i < app_alarm_count) && (app_alarm_icon_pending == 0u); i++)
  {
    const srv_user_config_alarm_t *a = &app_alarms[i];
    if (a->status != ALARM_ON)
    {
      continue;
    }

    const uint16_t target_min = (uint16_t) a->hours * 60u + a->minutes;
    const uint16_t dif_min =
      (uint16_t) ((target_min + 1440u - ((uint16_t) app_rtc_time.hours * 60u + app_rtc_time.minutes))
                  % 1440u);
    if ((dif_min > 0u) && (dif_min <= 30u))
    {
      app_alarm_icon_pending = 1u;
    }
  }
}

static void app_task_check_inactivity(void *arg)
{
  (void) arg;
  const uint32_t now_ms = HAL_GetTick();

  /* Any touch or display animation counts as activity */
  if (bsp_touch_take_activity() || srv_display_tick_is_active()
      || app_nav_ctx.menu_index == SRV_FUNCTION_SCREEN_PONG)
  {
    app_last_activity_ms = now_ms;
    return;
  }

  const uint32_t idle_ms = now_ms - app_last_activity_ms;

  switch (app_nav_ctx.screen)
  {
  case SRV_NAV_SCREEN_FUNC_MENU:
    if (idle_ms >= IDLE_BACK_TO_FUNC_TIMEOUT_MS)
    {
      srv_navigation_reset(&app_nav_ctx);
      app_last_activity_ms = now_ms;
    }
    break;
  case SRV_NAV_SCREEN_MENU:
    if (idle_ms >= IDLE_BACK_TO_MENU_TIMEOUT_MS)
    {
      srv_navigation_reset(&app_nav_ctx);
      app_last_activity_ms = now_ms;
    }
    break;
  default: break;
  }
}

static void app_task_update_sensor(void *arg)
{
  (void) arg;
  srv_sensor_manager_update(&app_sensor_manager, &app_rtc_date, &app_rtc_time);
}

static void app_task_update_graph(void *arg)
{
  (void) arg;
  srv_sensor_manager_read_flash(&app_sensor_manager,
                                srv_sensor_manager_get_epoch(&app_rtc_date, &app_rtc_time), 86400,
                                app_sensor_samples, 96, &app_sensor_samples_count);
  if (app_nav_ctx.menu_index == SRV_FUNCTION_SCREEN_GRAPH)
  {
    srv_graph_update_data(&app_sensor_manager, srv_sensor_manager_get_epoch(&app_rtc_date, &app_rtc_time),
                          app_graph_scope, 0);
    srv_graph_draw(app_graph_type);
  }
}
static void app_task_update_pong(void *arg)
{
  if (ssd1306_is_busy())
    return;
  srv_pong_update(&app_pong_manager, app_nav_ctx.func_index, app_nav_ctx.func_sup_index);
  srv_pong_render(&app_pong_manager);
  if (app_pong_manager.round_ended == true)
  {
    srv_task_scheduler_task_stop(app_pong_task_id);        // stop game loop
    app_nav_ctx.func_sub.pong  = SRV_PONG_FUNCTION_PAUSE;  // back to PAUSE
    app_nav_ctx.screen_changed = 1u;                       // trigger overlay redraw
  }
}

/* ----------------------------- Dispatcher --------------------------- */

static void app_handle_screen(srv_nav_context_t *ctx)
{
  switch (ctx->screen)
  {
  case SRV_NAV_SCREEN_HOME: app_handle_home(ctx); break;
  case SRV_NAV_SCREEN_MENU: app_handle_menu(ctx); break;
  case SRV_NAV_SCREEN_FUNC_MENU: app_handle_function(ctx); break;
  case SRV_NAV_SCREEN_ALARM: app_handle_alarm(ctx); break;
  default: break;
  }
}

/* ----------------------------- Screens ------------------------------ */
static void app_handle_home(srv_nav_context_t *ctx)
{
  if (app_clock_setting_active)
  {
    /* While editing, mirror editable values to display buffers */
    srv_get_clock_time(&app_clock_setting);

    app_rtc_time.seconds = 0u;
    app_rtc_time.hours   = app_clock_setting.hours;
    app_rtc_time.minutes = app_clock_setting.minutes;

    app_rtc_date.weekday = bsp_rtc_calc_weekday(app_rtc_date.year, app_rtc_date.month, app_rtc_date.day);
    app_rtc_date.day     = app_clock_setting.day;
    app_rtc_date.month   = app_clock_setting.month;
    app_rtc_date.year    = app_clock_setting.year + 2000u;
    srv_display_edit_clock(app_user_cfg.clock_mode, ctx->home_index);
  }
  switch (ctx->home_sub)
  {
  case SRV_HOME_SUBSTATES_OPTION_12_24:
    /* Toggle 12h/24h and redraw */
    if (app_rtc_time.is_12h == 0u)
    {
      bsp_rtc_switch_hour_mode(RTC_MODE_12H, &app_rtc_time);
    }
    else
    {
      bsp_rtc_switch_hour_mode(RTC_MODE_24H, &app_rtc_time);
    }

    ctx->home_sub = SRV_HOME_SUBSTATES_IDLE;
    break;

  case SRV_HOME_SUBSTATES_SETTING_TIME:
    /* Enter clock edit mode, seed from current time/date */
    app_clock_setting.hours   = app_rtc_time.hours;
    app_clock_setting.minutes = app_rtc_time.minutes;
    app_clock_setting.day     = app_rtc_date.day;
    app_clock_setting.month   = app_rtc_date.month;
    app_clock_setting.year    = app_rtc_date.year - 2000; /* store yy */
    srv_set_clock_time(&app_clock_setting);
    app_clock_setting_active = true;
    ctx->screen_changed      = 1u;
    ctx->home_sub            = SRV_HOME_SUBSTATES_IDLE;
    break;

  case SRV_HOME_SUBSTATES_CONFIRM_TIME:
    /* Commit edited time/date back to RTC */
    bsp_set_date(&app_rtc_date);
    bsp_set_time(&app_rtc_time);
    app_clock_setting_active = false;
    ctx->screen_changed      = 1u;
    ctx->home_sub            = SRV_HOME_SUBSTATES_IDLE;
    break;

  case SRV_HOME_SUBSTATES_GOBACK:
    /* Exit edit mode without changes */
    ctx->screen_changed      = 1u;
    ctx->home_sub            = SRV_HOME_SUBSTATES_IDLE;
    app_clock_setting_active = false;
    bsp_get_date(&app_rtc_date);
    bsp_get_time(&app_rtc_time);
    break;

  default: break;
  }
  if (app_need_redraw_display(ctx))
  {
    if (app_user_cfg.clock_mode == 0u)
    {
      srv_display_clock(&app_rtc_time, &app_rtc_date);
    }
    else
    {
      srv_display_analog_clock(&app_rtc_time, &app_rtc_date);
    }
  }
  if ((app_alarm_icon_pending == 1u))
  {
    srv_display_alarm_icon((bool) app_user_cfg.clock_mode);
  }
}

static void app_handle_menu(srv_nav_context_t *ctx)
{
  if (app_need_redraw_display(ctx))
  {
    srv_display_menu(ctx->menu_index);
  }

  if (ctx->func_sub.alarm == SRV_ALARM_FUNCTION_CONFIRM_TIME)
  {
    /* Save config updates caused in menu flows */
    srv_user_config_save(&app_user_cfg);
    SRV_NAV_SET_FUNC_IDLE(ctx);
  }
  else if (ctx->func_sub.stopwatch == SRV_STOPWATCH_FUNCTION_GOBACK)
  {
    app_stopwatch_initialized = false;
    SRV_NAV_SET_FUNC_IDLE(ctx);
  }
  else if (ctx->func_sub.pong == SRV_PONG_FUNCTION_GOBACK)
  {
    app_pong_initialized = false;
    SRV_NAV_SET_FUNC_IDLE(ctx);
  }
}

static void app_handle_function(srv_nav_context_t *ctx)
{
  if (app_need_redraw_display(ctx))
  {
    switch (ctx->menu_index)
    {
    case SRV_FUNCTION_SCREEN_STOPWATCH: app_handle_function_stopwatch(ctx); break;
    case SRV_FUNCTION_SCREEN_COUNTDOWN: app_handle_function_countdown(ctx); break;
    case SRV_FUNCTION_SCREEN_ALARM: app_handle_function_alarm(ctx); break;
    case SRV_FUNCTION_SCREEN_INDEX: app_handle_function_index(ctx); break;
    case SRV_FUNCTION_SCREEN_GRAPH: app_handle_function_graph(ctx); break;
    case SRV_FUNCTION_SCREEN_SETTING: app_handle_function_setting(ctx); break;
    case SRV_FUNCTION_SCREEN_PONG: app_handle_function_pong(ctx); break;
    default: break;
    }
  }
}

static void app_handle_alarm(srv_nav_context_t *ctx)
{
  if (ctx->func_sub.alarm == SRV_ALARM_FUNCTION_DISMISS)
  {
    bsp_notify_stop();
    app_snooze_alarm_cfg.status = ALARM_OFF;

    /* Return to previous screen */

    if (app_resume_screen == SRV_NAV_SCREEN_FUNC_MENU)
    {
      if (app_resume_menu_index == SRV_FUNCTION_SCREEN_STOPWATCH)
      {
        srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_PAUSE);
      }
      else if (app_resume_menu_index == SRV_FUNCTION_SCREEN_COUNTDOWN)
      {
        if (app_countdown_ready)
        {
          srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_PAUSE);
        }
        else
        {
          srv_display_countdown_presets(app_countdown_presets);
          srv_display_countdown_presets_direction(ctx->func_index);
        }
      }
    }
    ctx->screen         = app_resume_screen;
    ctx->menu_index     = app_resume_menu_index;
    ctx->screen_changed = 1u;
    SRV_NAV_SET_FUNC_IDLE(ctx);
    app_resume_screen = SRV_NAV_SCREEN_HOME;
    return;
  }

  if (ctx->func_sub.alarm == SRV_ALARM_FUNCTION_SNOOZE)
  {
    bsp_notify_stop();

    uint16_t total_min =
      (uint16_t) app_rtc_time.hours * 60u + app_rtc_time.minutes + app_user_cfg.snooze_time;
    total_min %= (24u * 60u);
    app_snooze_alarm_cfg.hours   = (uint8_t) (total_min / 60u);
    app_snooze_alarm_cfg.minutes = (uint8_t) (total_min % 60u);
    app_snooze_alarm_cfg.status  = ALARM_ON;

    if (app_resume_screen == SRV_NAV_SCREEN_FUNC_MENU)
    {
      if (app_resume_menu_index == SRV_FUNCTION_SCREEN_STOPWATCH)
      {
        srv_display_clear();
        srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_PAUSE);
      }
      else if (app_resume_menu_index == SRV_FUNCTION_SCREEN_COUNTDOWN)
      {
        if (app_countdown_ready)
        {
          srv_display_clear();
          srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_PAUSE);
        }
        else
        {
          ctx->func_index     = 0u;
          ctx->func_sup_index = 0u;
          srv_display_countdown_presets(app_countdown_presets);
          srv_display_countdown_presets_direction(ctx->func_index);
        }
      }
    }
    /* Return to previous screen */
    ctx->screen         = app_resume_screen;
    ctx->menu_index     = app_resume_menu_index;
    ctx->screen_changed = 1u;
    SRV_NAV_SET_FUNC_IDLE(ctx);
    app_resume_screen = SRV_NAV_SCREEN_HOME;
    return;
  }

  if (app_need_redraw_display(ctx))
  {
    srv_display_alarm_notify(app_rtc_time.hours, app_rtc_time.minutes);
  }
}

/* ------------------------- Function screens ------------------------- */
static void app_handle_function_stopwatch(srv_nav_context_t *ctx)
{
  if (ctx->func_sub.stopwatch == SRV_STOPWATCH_FUNCTION_START)
  {
    srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_START);
    SRV_NAV_SET_FUNC_IDLE(ctx);
  }
  else if (ctx->func_sub.stopwatch == SRV_STOPWATCH_FUNCTION_RESUME)
  {
    /* Toggle pause */
    SRV_NAV_SET_FUNC_IDLE(ctx);
    srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_PAUSE);
  }
  else if (ctx->func_sub.stopwatch == SRV_STOPWATCH_FUNCTION_RESET)
  {
    srv_display_stopwatch_mode(SRV_DISPLAY_STOPWATCH_MODE_RESET);
    SRV_NAV_SET_FUNC_IDLE(ctx);
  }
  if (!app_stopwatch_initialized)
  {
    srv_display_stopwatch();
    app_stopwatch_initialized = true;
  }
}

static void app_handle_function_countdown(srv_nav_context_t *ctx)
{
  if (app_countdown_ready)
  {
    if (ctx->func_sub.countdown == SRV_COUNTDOWN_FUNCTION_START)
    {
      srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_START);
      SRV_NAV_SET_FUNC_IDLE(ctx);
    }
    else if (ctx->func_sub.countdown == SRV_COUNTDOWN_FUNCTION_RESUME)
    {
      srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_PAUSE);
      bsp_notify_stop();
      SRV_NAV_SET_FUNC_IDLE(ctx);
    }
    else if (ctx->func_sub.countdown == SRV_COUNTDOWN_FUNCTION_RESET)
    {
      srv_display_countdown_mode(SRV_DISPLAY_COUNTDOWN_MODE_RESET);
      SRV_NAV_SET_FUNC_IDLE(ctx);
    }
    else if (ctx->func_sub.countdown == SRV_COUNTDOWN_FUNCTION_GOBACK)
    {
      app_countdown_ready = false;
      ctx->screen_changed = 1u;
      SRV_NAV_SET_FUNC_IDLE(ctx);
    }
    return;
  }

  switch (ctx->func_sub.countdown)
  {
  case SRV_COUNTDOWN_FUNCTION_IDLE:
    /* Show presets and current selection cursor */
    srv_display_countdown_presets(app_countdown_presets);
    srv_display_countdown_presets_direction(ctx->func_index);
    break;

  case SRV_COUNTDOWN_FUNCTION_CUSTOM:
    /* Load custom time from editor into preset[0] and preview */
    srv_get_countdown_time(&app_countdown_setting);
    app_countdown_presets[0][0] = app_countdown_setting.hours;
    app_countdown_presets[0][1] = app_countdown_setting.minutes;
    app_countdown_presets[0][2] = app_countdown_setting.seconds;

    srv_display_countdown(app_countdown_presets[ctx->func_index][0],
                          app_countdown_presets[ctx->func_index][1],
                          app_countdown_presets[ctx->func_index][2]);
    srv_display_countdown_direction(ctx->func_sup_index);
    break;

  case SRV_COUNTDOWN_FUNCTION_CONFIRM_TIME:
    /* Confirm selected time and arm for start */
    srv_display_countdown(app_countdown_presets[ctx->func_index][0],
                          app_countdown_presets[ctx->func_index][1],
                          app_countdown_presets[ctx->func_index][2]);
    app_countdown_ready = true;
    break;

  default: break;
  }
}

static void app_handle_function_alarm(srv_nav_context_t *ctx)
{
  switch (ctx->alarm_sub)
  {
  /* MENU: commit from staging only on SAVE; NOSAVE does nothing */
  case SRV_NAV_ALARM_MENU:
  {
    srv_set_alarm_count(app_alarm_count);

    switch (ctx->func_sub.alarm)
    {
    case SRV_ALARM_FUNCTION_DELETE:
      /* Remove selected alarm and compact array */
      for (uint8_t i = ctx->func_index; i + 1u < app_alarm_count; i++) app_alarms[i] = app_alarms[i + 1u];

      if (app_alarm_count > 0u)
        memset(&app_alarms[app_alarm_count - 1u], 0, sizeof(app_alarms[0]));

      /* Clamp selection after deletion */
      if (ctx->func_index >= app_alarm_count)
        ctx->func_index = (app_alarm_count > 0u) ? (uint8_t) (app_alarm_count - 1u) : 0u;

      if (app_alarm_count > 0u)
        app_alarm_count--;
      srv_user_config_set_alarms(&app_user_cfg, app_alarms, app_alarm_count);
      SRV_NAV_SET_FUNC_IDLE(ctx);
      break;

    case SRV_ALARM_FUNCTION_TOGGLE:
      /* Toggle enable flag and refresh UI icon */
      srv_display_alarm_toggle_icon(app_alarms, app_alarm_count, ctx->func_index);
      srv_user_config_set_alarms(&app_user_cfg, app_alarms, app_alarm_count);

      SRV_NAV_SET_FUNC_IDLE(ctx);
      break;

    case SRV_ALARM_FUNCTION_SAVE:
    {
      /* Commit from staging buffer -> alarms[] NOW */
      srv_date_time_setting_t staged_time;
      srv_get_alarm_time(&staged_time);

      if ((ctx->func_index == app_alarm_count) && (app_alarm_count < MAX_ALARMS))
      {
        app_alarms[app_alarm_count].hours   = staged_time.hours;
        app_alarms[app_alarm_count].minutes = staged_time.minutes;
        app_alarm_count++;
        srv_set_alarm_count(app_alarm_count);
      }
      else if (ctx->func_index < app_alarm_count)
      {
        app_alarms[ctx->func_index].hours   = staged_time.hours;
        app_alarms[ctx->func_index].minutes = staged_time.minutes;
      }

      srv_user_config_set_alarms(&app_user_cfg, app_alarms, app_alarm_count);
      ctx->screen_changed = 1u;
      SRV_NAV_SET_FUNC_IDLE(ctx);
      break;
    }

    case SRV_ALARM_FUNCTION_NOSAVE:
      /* Do nothing: staging is discarded implicitly */
      SRV_NAV_SET_FUNC_IDLE(ctx);
      break;

    default: break;
    }

    /* Redraw list */
    srv_display_alarm_list(app_alarms, app_alarm_count);
    srv_display_alarm_direction(ctx->func_index, app_alarms, app_alarm_count);
    break;
  }

  /* SETTINGS: seed and preview using staging; SAVE/NOSAVE handled in MENU */
  case SRV_NAV_ALARM_SETTINGS:
  {
    if (ctx->func_sub.alarm == SRV_ALARM_FUNCTION_CUSTOM)
    {
      /* Seed staging from current item or default 00:00 */
      srv_date_time_setting_t seed_time;
      if (ctx->func_index < app_alarm_count)
      {
        seed_time.hours   = app_alarms[ctx->func_index].hours;
        seed_time.minutes = app_alarms[ctx->func_index].minutes;
      }
      else
      {
        seed_time.hours   = 0u;
        seed_time.minutes = 0u;
      }
      srv_set_alarm_time(&seed_time);
      SRV_NAV_SET_FUNC_IDLE(ctx);
    }

    /* Read current staging and draw */
    srv_date_time_setting_t staged_time_for_view;
    srv_get_alarm_time(&staged_time_for_view);

    if (srv_setting_ringstone())
    {
      if (ctx->func_sub.alarm == SRV_ALARM_FUNCTION_SELECT_RINGSTONE)
      {
        app_alarms[ctx->func_index].tones = (app_alarms[ctx->func_index].tones + 1u) % 3u;
        SRV_NAV_SET_FUNC_IDLE(ctx);
      }
      srv_display_new_alarm_draw(staged_time_for_view.hours, staged_time_for_view.minutes,
                                 app_alarms[ctx->func_index].tones, 3);
    }
    else
    {
      srv_display_new_alarm_draw(staged_time_for_view.hours, staged_time_for_view.minutes,
                                 app_alarms[ctx->func_index].tones, 4);
    }
    break;
  }

  /* SETTINGS_TIME: preview only from staging; never modify app_alarms[] here */
  case SRV_NAV_ALARM_SETTINGS_TIME:
  {
    srv_date_time_setting_t staged_time_for_view;
    srv_get_alarm_time(&staged_time_for_view);

    srv_display_new_alarm_draw(staged_time_for_view.hours, staged_time_for_view.minutes,
                               app_alarms[ctx->func_index].tones, ctx->func_sup_index);
    break;
  }

  default: break;
  }
}
static void app_handle_function_index(srv_nav_context_t *ctx)
{
  /* Render sensor index pages based on selected mode */
  srv_task_scheduler_task_run_now(app_graph_task_id);
  static uint32_t app_latest_index;
  app_latest_index = (app_sensor_samples_count > 0) ? (app_sensor_samples_count - 1) : 0;
  switch (ctx->func_sub.index)
  {
  case SRV_INDEX_FUNCTION_HUMI_TEMP_C:
    /* Example placeholders for sensor values */
    srv_display_index(app_sensor_samples[app_latest_index].temperature,
                      app_sensor_samples[app_latest_index].humidity,
                      app_sensor_samples[app_latest_index].pm25, app_sensor_samples[app_latest_index].aqi,
                      SRV_DISPLAY_INDEX_MODE_HUMI_TEMP_C);
    break;

  case SRV_INDEX_FUNCTION_HUMI_TEMP_F:
    srv_display_index(app_sensor_samples[app_latest_index].temperature,
                      app_sensor_samples[app_latest_index].humidity,
                      app_sensor_samples[app_latest_index].pm25, app_sensor_samples[app_latest_index].aqi,
                      SRV_DISPLAY_INDEX_MODE_HUMI_TEMP_F);
    break;

  case SRV_INDEX_FUNCTION_DUST_AQI:
    srv_display_index(app_sensor_samples[app_latest_index].temperature,
                      app_sensor_samples[app_latest_index].humidity,
                      app_sensor_samples[app_latest_index].pm25, app_sensor_samples[app_latest_index].aqi,
                      SRV_DISPLAY_INDEX_MODE_DUST_AQI);
    break;

  default:
    /* Fallback safety */
    ctx->func_sub.index = SRV_INDEX_FUNCTION_HUMI_TEMP_C;
    break;
  }
}
static void app_handle_function_graph(srv_nav_context_t *ctx)
{
  srv_task_scheduler_task_run_now(app_graph_task_id);

  static uint8_t scope = 0;
  if (ctx->func_sub.graph == SRV_GRAPH_FUNCTION_SCOPE)
  {
    scope++;
    scope %= 3;
    switch (scope)
    {
    case 0: app_graph_scope = SRV_GRAPH_SCOPE_12H; break;
    case 1: app_graph_scope = SRV_GRAPH_SCOPE_6H; break;
    case 2: app_graph_scope = SRV_GRAPH_SCOPE_1H; break;
    default: break;
    }
  }
}

static void app_handle_function_setting(srv_nav_context_t *ctx)
{
  static uint8_t snooze_level    = 0;
  static uint8_t sample_level    = 0;
  static uint8_t sensitive_level = 0;

  if (ctx->func_sub.setting == SRV_SETTING_FUNCTION_TOGGLE)
  {
    switch (ctx->func_index)
    {
    case 0u:  // setting snooze time
      snooze_level++;
      snooze_level %= APP_ARR_LEN(app_snooze_time_options);
      app_user_cfg.snooze_time = app_snooze_time_options[snooze_level];
      break;
    case 1u:  // setting sampling time
      sample_level++;
      sample_level %= APP_ARR_LEN(app_sampling_time_options);
      app_user_cfg.sampling.sampling_time_ms = app_sampling_time_options[sample_level];
      srv_task_scheduler_task_set_period(app_sensor_task_id, app_user_cfg.sampling.sampling_time_ms);

      app_sensor_manager.sampling_time_ms = app_user_cfg.sampling.sampling_time_ms;
      break;
    case 2u:  // setting sensitive of filter
      sensitive_level++;
      sensitive_level %= APP_ARR_LEN(app_filter_sensitivity_options);
      app_user_cfg.sampling.sensitive_of_filter = app_filter_sensitivity_options[sensitive_level];
      srv_task_scheduler_task_set_period(app_graph_task_id,
                                         (450000 - app_sensor_manager.sensitive_of_filter * 1000));

      app_sensor_manager.sensitive_of_filter = app_user_cfg.sampling.sensitive_of_filter;
      break;
    case 3u:  // setting display mode
      app_user_cfg.display_mode ^= 1u;
      srv_display_set_mode(app_user_cfg.display_mode);
      srv_display_clear();
      break;
    case 4u:  // setting clock mode
      app_user_cfg.clock_mode ^= 1u;
      break;
    case 5u:  // reset defaults setting
      srv_user_config_reset_defaults(&app_user_cfg);

      break;
    default: break;
    }
    ctx->func_sub.setting = SRV_SETTING_FUNCTION_IDLE;
    srv_user_config_save(&app_user_cfg);
  }
  for (uint8_t i = 0; i < 3; i++)
  {
    if (app_user_cfg.snooze_time == app_snooze_time_options[i])
    {
      snooze_level = i;
    }
    if (app_user_cfg.sampling.sampling_time_ms == app_sampling_time_options[i])
    {
      sample_level = i;
    }
    if (app_user_cfg.sampling.sensitive_of_filter == app_filter_sensitivity_options[i])
    {
      sensitive_level = i;
    }
  }
  srv_display_setting(&app_user_cfg, snooze_level, sample_level, sensitive_level);
  srv_display_setting_direction(ctx->func_index);
}
static void app_handle_function_pong(srv_nav_context_t *ctx)
{
  switch (ctx->func_sub.pong)
  {
  case SRV_PONG_FUNCTION_IDLE:
    /* menu 1P/2P */
    if (!app_pong_initialized)
    {
      srv_display_pong();
      app_pong_initialized = true;
    }
    srv_display_pong_direction((uint8_t) srv_nav_pong_is_two_players());
    bsp_notify_song(sfx_nav_select, 90);
    break;

  case SRV_PONG_FUNCTION_ENTER_GAME:
    /* init once, do NOT run yet */
    app_pong_initialized = false;
    srv_pong_init(&app_pong_manager, (uint8_t) srv_nav_pong_is_two_players());
    srv_task_scheduler_task_stop(app_pong_task_id);          // ensure stopped
    ctx->func_sub.pong           = SRV_PONG_FUNCTION_PAUSE;  // wait for START key
    app_pong_manager.round_ended = true;
    break;

  case SRV_PONG_FUNCTION_START:
    /* run game loop */
    if (app_pong_manager.round_ended == true)
    {
      srv_task_scheduler_task_start(app_pong_task_id);
      srv_pong_reset_round(&app_pong_manager);
    }
    srv_task_scheduler_task_start(app_pong_task_id);
    break;

  case SRV_PONG_FUNCTION_PAUSE:
    /* stop game loop, safe to draw overlays if needed */
    srv_task_scheduler_task_stop(app_pong_task_id);
    if (app_pong_manager.round_ended == false)
    {
      srv_display_pong_pause();
    }
    break;

  default: break;
  }
}
static inline uint8_t app_need_redraw_display(srv_nav_context_t *ctx)
{
  if (ctx->screen_changed)
  {
    ctx->screen_changed = 0u;
    return 1u;
  }
  return 0u;
}

/* End of file -------------------------------------------------------- */

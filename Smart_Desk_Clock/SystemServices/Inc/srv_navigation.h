/**
 * @file       srv_navigation.c
 * @copyright  Copyright (C) 2019 ITRVN.
 * @license    Fiot License.
 * @version    1.0.3
 * @date       2025-08-28
 * @author     Phuong Mai
 * @brief      Navigation state machine and UI event handling
 */

/* Define to prevent recursive inclusion ------------------------------ */

#ifndef INC_SRV_NAVIGATION_H_
#define INC_SRV_NAVIGATION_H_

/* Includes ----------------------------------------------------------- */

#include "bsp_touch.h"
/* Public defines ----------------------------------------------------- */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Top-level screens of the UI.
 */
typedef enum
{
  SRV_NAV_SCREEN_HOME = 0, /**< Home screen */
  SRV_NAV_SCREEN_ALARM,    /**< Alarm screen */
  SRV_NAV_SCREEN_MENU,     /**< Main menu screen */
  SRV_NAV_SCREEN_FUNC_MENU /**< Functional menu screen */
} srv_nav_screen_t;
typedef enum
{
  SRV_NAV_ALARM_MENU = 0,      /**< Home screen */
  SRV_NAV_ALARM_SETTINGS,      /**< Alarm screen */
  SRV_NAV_ALARM_SETTINGS_TIME, /**< Main menu screen */
} srv_nav_alarm_sub_t;
typedef struct
{
  uint8_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hours;    // 0-23
  uint8_t minutes;  // 0-59
  uint8_t seconds;  // 0-59
} srv_date_time_setting_t;

/**
 * @brief Substates for the FUNCTION menu screen.
 */
typedef enum
{
  SRV_ALARM_FUNCTION_IDLE = 0,
  SRV_ALARM_FUNCTION_CONFIRM_TIME,
  SRV_ALARM_FUNCTION_TOGGLE,
  SRV_ALARM_FUNCTION_SELECT_RINGSTONE,
  SRV_ALARM_FUNCTION_SAVE,
  SRV_ALARM_FUNCTION_NOSAVE,
  SRV_ALARM_FUNCTION_CUSTOM,
  SRV_ALARM_FUNCTION_SNOOZE,
  SRV_ALARM_FUNCTION_DISMISS,
  SRV_ALARM_FUNCTION_DELETE
} srv_nav_alarm_func_t;

typedef enum
{
  SRV_STOPWATCH_FUNCTION_IDLE = 0,
  SRV_STOPWATCH_FUNCTION_START,
  SRV_STOPWATCH_FUNCTION_RESUME,
  SRV_STOPWATCH_FUNCTION_RESET,
  SRV_STOPWATCH_FUNCTION_GOBACK,
  SRV_STOPWATCH_FUNCTION_ENTER,
} srv_nav_stopwatch_func_t;

typedef enum
{
  SRV_COUNTDOWN_FUNCTION_IDLE = 0,
  SRV_COUNTDOWN_FUNCTION_START,
  SRV_COUNTDOWN_FUNCTION_RESUME,
  SRV_COUNTDOWN_FUNCTION_RESET,
  SRV_COUNTDOWN_FUNCTION_CONFIRM_TIME,
  SRV_COUNTDOWN_FUNCTION_GOBACK,
  SRV_COUNTDOWN_FUNCTION_CUSTOM,
} srv_nav_countdown_func_t;
typedef enum
{
  SRV_INDEX_FUNCTION_HUMI_TEMP_C = 0,
  SRV_INDEX_FUNCTION_IDLE,
  SRV_INDEX_FUNCTION_HUMI_TEMP_F,
  SRV_INDEX_FUNCTION_DUST_AQI,
} srv_nav_index_func_t;
typedef enum
{
  SRV_GRAPH_FUNCTION_IDLE = 0,
  SRV_GRAPH_FUNCTION_SCOPE,
  SRV_GRAPH_FUNCTION_MODE,
} srv_nav_graph_func_t;
typedef enum
{
  SRV_SETTING_FUNCTION_IDLE = 0,
  SRV_SETTING_FUNCTION_TOGGLE
} srv_nav_setting_func_t;
typedef enum
{
  SRV_PONG_FUNCTION_IDLE = 0,
  SRV_PONG_FUNCTION_ENTER_GAME,
  SRV_PONG_FUNCTION_START,
  SRV_PONG_FUNCTION_PAUSE,
  SRV_PONG_FUNCTION_END,
  SRV_PONG_FUNCTION_GOBACK,
} srv_nav_pong_func_t;
typedef union
{
  srv_nav_alarm_func_t     alarm;
  srv_nav_stopwatch_func_t stopwatch;
  srv_nav_countdown_func_t countdown;
  srv_nav_index_func_t     index;
  srv_nav_graph_func_t     graph;
  srv_nav_setting_func_t   setting;
  srv_nav_pong_func_t      pong;
} srv_nav_func_sub_u;

/**
 * @brief Substates for the HOME screen.
 */
typedef enum
{
  SRV_HOME_SUBSTATES_IDLE,         /**< Idle state in HOME screen */
  SRV_HOME_SUBSTATES_OPTION_12_24, /**< Option 12 24 selected */
  SRV_HOME_SUBSTATES_SETTING_TIME,
  SRV_HOME_SUBSTATES_CONFIRM_TIME,
  SRV_HOME_SUBSTATES_GOBACK,
} srv_nav_home_sub_t;

/**
 * @brief Functional screens available in the FUNC menu.
 *
 */
typedef enum
{
  SRV_FUNCTION_SCREEN_ALARM = 0, /**< Alarm screen */
  SRV_FUNCTION_SCREEN_STOPWATCH, /**< Stopwatch screen */
  SRV_FUNCTION_SCREEN_COUNTDOWN, /**< Countdown screen */
  SRV_FUNCTION_SCREEN_INDEX,     /**< Index screen */
  SRV_FUNCTION_SCREEN_GRAPH,     /**< Graph screen */
  SRV_FUNCTION_SCREEN_SETTING,   /**< Setting screen */
  SRV_FUNCTION_SCREEN_PONG,
} srv_nav_func_screen_t;

/**
 * @brief Navigation state and context.
 *
 * This structure stores the current screen, substate,
 * navigation indexes, and status flags used by the UI layer.
 */
typedef struct
{
  srv_nav_screen_t screen; /**< Current top-level screen */

  srv_nav_home_sub_t  home_sub; /**< HOME screen substate */
  srv_nav_func_sub_u  func_sub;
  srv_nav_alarm_sub_t alarm_sub;

  uint8_t               home_index;
  srv_nav_func_screen_t menu_index; /**< Selected menu item index */
  uint8_t               func_index; /**< Selected function menu index */
  uint8_t               func_sup_index;

  /* One-shot flags for UI updates */
  uint8_t screen_changed; /**< Set to 1 when the screen changes */
} srv_nav_context_t;
/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */
/* Public function prototypes ----------------------------------------- */
/**
 * @brief Initialize the navigation context to default values.
 * @param ctx Pointer to navigation context. Must not be NULL.
 * @note Resets screen, indices, and sub-state to idle.
 */
void srv_navigation_init(srv_nav_context_t *ctx);

/**
 * @brief Reset navigation runtime state without reinitializing static config.
 * @param nav Pointer to navigation context. Must not be NULL.
 * @note Clears transient flags, indices, and returns to a safe screen.
 */
void srv_navigation_reset(srv_nav_context_t *nav);

/**
 * @brief Poll inputs and advance the navigation state machine.
 * @param ctx Pointer to navigation context. Must not be NULL.
 * @note Reads touch/key events from BSP and dispatches to the active screen handler.
 */
void srv_navigation_update(srv_nav_context_t *ctx);

/**
 * @brief Set countdown time.
 * @param cd Pointer to HH:MM:SS structure. Hours 0..99, minutes 0..59, seconds 0..59.
 */
void srv_set_countdown_time(const srv_date_time_setting_t *cd);

/**
 * @brief Get current countdown time.
 * @param cd Output pointer to HH:MM:SS structure. Must not be NULL.
 */
void srv_get_countdown_time(srv_date_time_setting_t *cd);

/**
 * @brief Get current clock time being edited or displayed.
 * @param clk Output pointer to HH:MM:SS (and optional date fields if present).
 */
void srv_get_clock_time(srv_date_time_setting_t *clk);

/**
 * @brief Set clock time to be applied to RTC or UI.
 * @param clk Pointer to time structure. Validates field ranges before apply.
 */
void srv_set_clock_time(const srv_date_time_setting_t *clk);

/**
 * @brief Get the time of the selected alarm entry.
 * @param alarm Output pointer to HH:MM structure (seconds ignored if unused).
 */
void srv_get_alarm_time(srv_date_time_setting_t *alarm);

/**
 * @brief Set the time of the selected alarm entry.
 * @param alarm Pointer to HH:MM structure. Validates field ranges before apply.
 */
void srv_set_alarm_time(const srv_date_time_setting_t *alarm);

/**
 * @brief Set active alarm count.
 * @param cnt Number of alarms to track/display. Typically 0..8.
 */
void srv_set_alarm_count(uint8_t cnt);

/**
 * @brief Get active alarm count.
 * @return Current number of alarms.
 */
uint8_t srv_get_alarm_count(void);

/**
 * @brief Toggle or apply the ringtone (ringstone) selection in settings.
 * @return true on success, false on invalid state.
 */
bool srv_setting_ringstone(void);

bool srv_nav_pong_is_two_players(void);

#endif /* INC_SRV_SRV_NAV_IGATION_H_ */

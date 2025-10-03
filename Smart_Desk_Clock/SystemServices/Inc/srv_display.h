/**
 * @file       srv_display.h
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-8-20
 * @author     Bach Pham
 *
 * @brief   OLED display service for SSD1306 128x64.
 * @details Renders digital/analog clocks, stopwatch, countdown, alarm list/editor,
 *          environmental indexes, and settings. Uses srv_task_scheduler for ticks.
 *          Supports dark/light themes via srv_user_config_display_mode_t.
 */
#ifndef SRV_DISPLAY_H
#define SRV_DISPLAY_H

#include "bsp_display.h"
#include "bsp_rtc.h"
#include "srv_user_config.h"
#include "ssd1306.h"

#include <stdint.h>

typedef enum
{
  SRV_DISPLAY_COUNTDOWN_MODE_START,
  SRV_DISPLAY_COUNTDOWN_MODE_PAUSE,
  SRV_DISPLAY_COUNTDOWN_MODE_RESET,
  SRV_DISPLAY_COUNTDOWN_MODE_DONE
} srv_display_countdown_mode_t;
typedef enum
{
  SRV_DISPLAY_STOPWATCH_MODE_DONE,
  SRV_DISPLAY_STOPWATCH_MODE_START,
  SRV_DISPLAY_STOPWATCH_MODE_PAUSE,
  SRV_DISPLAY_STOPWATCH_MODE_RESET,
} srv_display_stopwatch_mode_t;
typedef enum
{
  SRV_DISPLAY_INDEX_MODE_HUMI_TEMP_C,
  SRV_DISPLAY_INDEX_MODE_HUMI_TEMP_F,
  SRV_DISPLAY_INDEX_MODE_DUST_AQI,
} srv_display_index_mode_t;

/** Initialize display hardware and create internal tick task. */
void srv_display_init(void);

/** Check whether the internal tick task is running.
 *  @return true if running; false otherwise.
 */
bool srv_display_tick_is_active(void);

/** Query whether countdown finished since last START.
 *  @return true if countdown reached zero.
 */
bool srv_display_countdown_finished(void);

/** Set dark/light display mode.
 *  @param mode  DISPLAY_MODE_DARK or DISPLAY_MODE_LIGHT.
 */
void srv_display_set_mode(srv_user_config_display_mode_t mode);

/** Clear the whole screen using the current background color. */
void srv_display_clear(void);

/** Show the ITR splash screen at boot and auto-clear after a fixed delay. */
void srv_display_init_itr(void);

/** Draw digital clock and date (centered).
 *  @param time  RTC time (supports 12/24h). Must not be NULL.
 *  @param date  RTC date. Must not be NULL.
 */
void srv_display_clock(const bsp_rtc_time_t *time, const bsp_rtc_date_t *date);

/** Draw analog clock face with hands and a date block.
 *  @param time  RTC time; may be NULL to draw face only.
 *  @param date  RTC date; may be NULL to omit right-side date block.
 */
void srv_display_analog_clock(const ds1307_time_t *time, const ds1307_date_t *date);

/** Highlight the editable field of the clock UI.
 *  @param mode   0: digital, 1: analog.
 *  @param index  Digital: 0=hour, 1=minute, 3=month, 4=day.
 *                Analog:  0=weekday, 1=day,   2=month, 3=year.
 */
void srv_display_edit_clock(uint8_t mode, uint8_t index);

/** Render main menu and highlight the selected item.
 *  @param index  Current menu index.
 */
void srv_display_menu(uint8_t index);

/** Initialize stopwatch screen at 00:00.00 and show Pause icon. */
void srv_display_stopwatch(void);

/** Control stopwatch state and redraw accordingly.
 *  @param mode  SRV_DISPLAY_STOPWATCH_MODE_START/PAUSE/RESET/DONE.
 *  @note START runs 10 ms ticks. PAUSE stops ticks. RESET zeroes time.
 *        DONE stops and keeps the current value on screen.
 */
void srv_display_stopwatch_mode(srv_display_stopwatch_mode_t mode);

/** Set initial countdown value and draw countdown screen.
 *  @param hours   0..99 (UI limited by layout).
 *  @param minutes 0..59.
 *  @param seconds 0..59.
 *  @note Does not start ticking until COUNTDOWN_MODE_START.
 */
void srv_display_countdown(uint8_t hours, uint8_t minutes, uint8_t seconds);

/** Highlight the active field in countdown editor.
 *  @param index  0=hour, 1=minute, 2=second.
 */
void srv_display_countdown_direction(uint8_t index);

/** Control countdown state machine and redraw.
 *  @param mode  SRV_DISPLAY_COUNTDOWN_MODE_START/PAUSE/RESET/DONE.
 *  @note START resumes from remaining time if paused, else from initial value.
 */
void srv_display_countdown_mode(srv_display_countdown_mode_t mode);

/** Draw four countdown presets.
 *  @param presets  Array [4][3] = {HH,MM,SS}. Row 0 is CUSTOM label.
 */
void srv_display_countdown_presets(uint8_t presets[4][3]);

/** Highlight the selected countdown preset row.
 *  @param index  0..3.
 */
void srv_display_countdown_presets_direction(uint8_t index);

/** Draw one alarm row (HH:MM and ON/OFF icon).
 *  @param a  Alarm descriptor. Must not be NULL.
 *  @param x  Left coordinate in pixels.
 *  @param y  Baseline coordinate in pixels.
 */
void srv_display_alarm_item(const srv_user_config_alarm_t *a, int x, int y);

/** Render a paginated alarm list (4 per page).
 *  @param alarms  Alarm array. May be empty.
 *  @param count   Number of items in alarms.
 */
void srv_display_alarm_list(const srv_user_config_alarm_t *alarms, size_t count);

/** Handle list navigation highlight, including page changes and “+” slot.
 *  @param index   Global selected index (0..count or count for “+”).
 *  @param alarms  Alarm array.
 *  @param count   Number of items in alarms.
 */
void srv_display_alarm_direction(uint8_t index, const srv_user_config_alarm_t *alarms, size_t count);

/** Toggle an alarm ON/OFF and update only the icon on screen.
 *  @param alarms  Alarm array.
 *  @param count   Number of items.
 *  @param index   Target item index.
 */
void srv_display_alarm_toggle_icon(srv_user_config_alarm_t *alarms, size_t count, uint8_t index);

/** Draw the “new alarm” editor screen.
 *  @param hours  0..23.
 *  @param minutes 0..59.
 *  @param tone   Alarm tone enum value.
 *  @param index  Initial highlight field (hour/minute/tone/time zone).
 */
void srv_display_new_alarm_draw(uint8_t                      hours,
                                uint8_t                      minutes,
                                srv_user_config_alarm_tone_t tone,
                                uint8_t                      index);

/** Move highlight in the “new alarm” editor.
 *  @param index  0=hour, 1=minute, 3=tone, 4=time zone.
 */
void srv_display_new_alarm_direction(uint8_t index);

/** Draw the small alarm icon on the home screen.
 *  @param mode  false=digital layout position, true=analog layout position.
 */
void srv_display_alarm_icon(bool mode);

/** Draw the active-alarm notification screen with Stop and Snooze hints.
 *  @param hours   Alarm time hour.
 *  @param minutes Alarm time minute.
 */
void srv_display_alarm_notify(uint8_t hours, uint8_t minutes);

/** Draw environment “index” screens.
 *  @param temperature  In tenths of °C (e.g., 253 = 25.3°C).
 *  @param humidity     In tenths of %RH.
 *  @param dust_density In tenths of µg/m³.
 *  @param aqi          Air Quality Index number.
 *  @param mode         SRV_DISPLAY_INDEX_MODE_* selector.
 *  @note HUMI_TEMP_F converts °C to °F internally for display.
 */
void srv_display_index(int16_t                  temperature,
                       int16_t                  humidity,
                       int16_t                  dust_density,
                       int16_t                  aqi,
                       srv_display_index_mode_t mode);

/** Draw settings page with progress bars and current values.
 *  @param config          Current user config.
 *  @param snooze_level    0/1/2 → 33/66/99%.
 *  @param sample_level    0/1/2 → 33/66/99%.
 *  @param sensitive_level 0/1/2 → 33/66/99%.
 */
void srv_display_setting(srv_user_config_t *config,
                         uint8_t            snooze_level,
                         uint8_t            sample_level,
                         uint8_t            sensitive_level);

/** Highlight the selected setting tile.
 *  @param index  0=Snooze, 1=Sampling, 2=Sensitive, 3=Screen mode,
 *                4=Clock mode, 5=Defaults.
 */
void srv_display_setting_direction(uint8_t index);

/**
 *  @brief  Init pong game screen and menu
 */
void srv_display_pong(void);

/**
 *  @brief  Selection mode in menu
 *  @param  index  0 = Singleplayer, 1 = Multiplayer.
 */
void srv_display_pong_direction(uint8_t index);

/**
 *  @brief  Draw the pong game score screen
 *  @param  left_score   Player 1 score.
 *  @param  right_score  Player 2 score.
 */
void srv_display_pong_scores(uint8_t left_score, uint8_t right_score);

/**
 *  @brief  Draw the pong game score screen for 1 player mode
 *  @param  hit   Current hit count for Player.
 */
void srv_display_pong_score_1P(uint16_t hit);

/**
 *  @brief  Pause the pong game
 */
void srv_display_pong_pause(void);

/**
 *  @brief  Player 1 wins screen
 */
void srv_display_pong_win_p1(void);

/**
 *  @brief  Player 2 wins screen
 */
void srv_display_pong_win_p2(void);
#endif /* SRV_DISPLAY_H */

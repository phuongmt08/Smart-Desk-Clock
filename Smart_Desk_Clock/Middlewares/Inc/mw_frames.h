/**
 * @file       mw_frames.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-09-03
 * @author     Bach Pham
 * @author     Tai Tran
 *
 * @brief      Extern declarations of bitmaps and icons for SSD1306 display.
 *
 * @note       Contains all frame/icon references used in Smart Desk Clock UI.
 * @example    mw_frames.c
 *             Defines actual bitmap arrays and dimension values.
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef SSD1306_FRAMES_H
#define SSD1306_FRAMES_H

/* Includes ----------------------------------------------------------- */
#include <stdint.h>

/* Public variables --------------------------------------------------- */
// ITR Logo
extern const unsigned char itr_logo[];
extern const uint16_t      itr_logo_width;
extern const uint16_t      itr_logo_height;

// Declare bitmap Menu_1
extern const unsigned char menu_1[];
extern const uint16_t      menu_1_width;
extern const uint16_t      menu_1_height;

// Declare bitmap Menu_2
extern const unsigned char menu_2[];
extern const uint16_t      menu_2_width;
extern const uint16_t      menu_2_height;
#endif

// Declare bitmap Alarm
extern const unsigned char Alarm[];
extern const uint16_t      Alarm_width;
extern const uint16_t      Alarm_height;

// Countdown RUN frame
extern const unsigned char icon_run[];
extern const uint16_t      icon_run_width;
extern const uint16_t      icon_run_height;

// Countdown PAUSE frame
extern const unsigned char icon_pause[];
extern const uint16_t      icon_pause_width;
extern const uint16_t      icon_pause_height;

// Alarm icon in main screen when alarm avaiable
extern const unsigned char icon_alarm[];
extern const uint16_t      icon_alarm_width;
extern const uint16_t      icon_alarm_height;

// Index icons and frames
extern const unsigned char icon_index_temperature[];
extern const uint16_t      icon_index_temperature_width;
extern const uint16_t      icon_index_temperature_height;

// Humidity icon
extern const unsigned char icon_index_humidity[];
extern const uint16_t      icon_index_humidity_width;
extern const uint16_t      icon_index_humidity_height;

// Dust icon
extern const unsigned char icon_index_dust[];
extern const uint16_t      icon_index_dust_width;
extern const uint16_t      icon_index_dust_height;

// Celsius degree icon
extern const unsigned char icon_index_oc[];
extern const uint16_t      icon_index_oc_width;
extern const uint16_t      icon_index_oc_height;

// Fahrenheit degree icon
extern const unsigned char icon_index_of[];
extern const uint16_t      icon_index_of_width;
extern const uint16_t      icon_index_of_height;

// Microgram per cubic meter icon
extern const unsigned char icon_index_ugm3[];
extern const uint16_t      icon_index_ugm3_width;
extern const uint16_t      icon_index_ugm3_height;

// Milligram per cubic meter icon
extern const unsigned char icon_index_mgm3[];
extern const uint16_t      icon_index_mgm3_width;
extern const uint16_t      icon_index_mgm3_height;

// Temperature & Humidity frame
extern const unsigned char frame_index_temp_humid[];
extern const uint16_t      frame_index_temp_humid_width;
extern const uint16_t      frame_index_temp_humid_height;

// Dust & AQI frame
extern const unsigned char frame_index_dust_aqi[];
extern const uint16_t      frame_index_dust_aqi_width;
extern const uint16_t      frame_index_dust_aqi_height;

// Percentage icon
extern const unsigned char icon_index_percentage[];
extern const uint16_t      icon_index_percentage_width;
extern const uint16_t      icon_index_percentage_height;

// Setting icons
// Sampling icon
extern const unsigned char icon_setting_sampling[];
extern const uint16_t      icon_setting_sampling_width;
extern const uint16_t      icon_setting_sampling_height;

// Save icon
extern const unsigned char icon_setting_save[];
extern const uint16_t      icon_setting_save_width;
extern const uint16_t      icon_setting_save_height;

// Screen mode icon
extern const unsigned char icon_setting_screen_mode[];
extern const uint16_t      icon_setting_screen_mode_width;
extern const uint16_t      icon_setting_screen_mode_height;

// Analog clock mode icon
extern const unsigned char icon_setting_clock_mode_analog[];
extern const uint16_t      icon_setting_clock_mode_analog_width;
extern const uint16_t      icon_setting_clock_mode_analog_height;

// Digital clock mode icon
extern const unsigned char icon_setting_clock_mode_digital[];
extern const uint16_t      icon_setting_clock_mode_digital_width;
extern const uint16_t      icon_setting_clock_mode_digital_height;

// Reset icon
extern const unsigned char icon_setting_reset[];
extern const uint16_t      icon_setting_reset_width;
extern const uint16_t      icon_setting_reset_height;

// Progress bar frames 1/3
extern const unsigned char frame_setting_progress_bar_33[];
extern const uint16_t      frame_setting_progress_bar_33_width;
extern const uint16_t      frame_setting_progress_bar_33_height;

// Progress bar frames 2/3
extern const unsigned char frame_setting_progress_bar_66[];
extern const uint16_t      frame_setting_progress_bar_66_width;
extern const uint16_t      frame_setting_progress_bar_66_height;

// Progress bar frames 3/3
extern const unsigned char frame_setting_progress_bar_99[];
extern const uint16_t      frame_setting_progress_bar_99_width;
extern const uint16_t      frame_setting_progress_bar_99_height;

// Sensitivity icon
extern const unsigned char icon_setting_sensity[];
extern const uint16_t      icon_setting_sensity_width;
extern const uint16_t      icon_setting_sensity_height;

// Pong game assets
// Pong logo
extern const unsigned char frame_pong_logo[];  // 36, 7
extern const uint16_t      frame_pong_logo_width;
extern const uint16_t      frame_pong_logo_height;

// Pong menu
extern const unsigned char frame_pong_menu[];  // 0, 0
extern const uint16_t      frame_pong_menu_width;
extern const uint16_t      frame_pong_menu_height;

// Pong pause
extern const unsigned char frame_pong_pause[];  // 5, 10
extern const uint16_t      frame_pong_pause_width;
extern const uint16_t      frame_pong_pause_height;

// Pong lose
extern const unsigned char frame_pong_lose[];  // 10, 10
extern const uint16_t      frame_pong_lose_width;
extern const uint16_t      frame_pong_lose_height;

// Pong win player 1
extern const unsigned char frame_pong_win_p1[];
extern const uint16_t      frame_pong_win_p1_width;
extern const uint16_t      frame_pong_win_p1_height;

// Pong win player 2
extern const unsigned char frame_pong_win_p2[];
extern const uint16_t      frame_pong_win_p2_width;
extern const uint16_t      frame_pong_win_p2_height;

// Pong score in multiplayer mode
extern const unsigned char frame_pong_score[];
extern const uint16_t      frame_pong_score_width;
extern const uint16_t      frame_pong_score_height;

// Pong score in 1 player mode
extern const unsigned char frame_pong_score_1P[];
extern const uint16_t      frame_pong_score_1P_width;
extern const uint16_t      frame_pong_score_1P_height;
/* End of file -------------------------------------------------------- */

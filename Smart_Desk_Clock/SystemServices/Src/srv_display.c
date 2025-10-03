/**
 * @file       srv_display.c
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
/* Includes ----------------------------------------------------------- */

#include "srv_display.h"

#include "bsp_delay.h"
#include "math.h"
#include "mw_fonts.h"
#include "mw_frames.h"
#include "srv_task_scheduler.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Private defines ---------------------------------------------------- */

#define ROW_H                  15   // pixel height per row
#define START_X                3    // start x offset
#define START_Y                3    // start y offset
#define MAX_PER_PAGE           4    // Maximum option in a menu page
#define MAX_ALARMS             8    // Maximum alarm
#define SCREEN_H               64   // Screen height
#define SCREEN_W               128  // Screen width
#define STD_START_X            3
#define STD_START_Y            3

// Digital Clock

// Analog Clock

// ITR Logo position
#define ITR_LOGO_X1            42  // Top left corner x
#define ITR_LOGO_Y1            17  // Top left corner y
#define ITR_LOGO_X2            85  // Bottom right corner x
#define ITR_LOGO_Y2            46  // Bottom right corner y

// New alarm
#define NEW_ALARM_TIME_X       25  // Top left corner HH:MM x
#define NEW_ALARM_TIME_Y       10  // Top left corner HH:MM y
#define NEW_ALARM_TONE_LABEL_X 10  // Top left corner Tone x
#define NEW_ALARM_TONE_LABEL_Y 44  // Top left corner Tone y
#define NEW_ALARM_TONE_NAME_X  90  // Top left corner tone name x
#define NEW_ALARM_TONE_NAME_Y  44  // Top left corner tone name y

#define M_PI                   3.14159265358979323846

/* Private enumerate/structure ---------------------------------------- */
typedef enum
{
  SRV_DISPLAY_TICK_NONE = 0,
  SRV_DISPLAY_TICK_SW,
  SRV_DISPLAY_TICK_CD
} srv_display_tick_mode_t;

/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
/* Private variables -------------------------------------------------- */
static srv_user_config_display_mode_t current_mode = DISPLAY_MODE_DARK;
static size_t                         current_page = 0;

// Declare array for srv_display_clock
static const char *weekday_str[]      = { "Invalid", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
static const char *month_str[]        = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static const char *alarm_tone_names[] = { "Radar", "HPBD", "TTLS" };

int                            tick_task_id          = -1;
static volatile uint32_t       sw_ms                 = 0;
static volatile int32_t        cd_sec                = 0;
static uint32_t                cd_init_sec           = 0;
static srv_display_tick_mode_t tick_mode             = SRV_DISPLAY_TICK_NONE;
bool                           is_countdown_finished = false;
typedef struct
{
  uint8_t x1, y1, x2, y2;
} rect_t;
static const rect_t menu_rects[] = {
  { 0, 0, 120, 17 },   // item 0
  { 0, 20, 120, 42 },  // item 1
  { 0, 44, 120, 62 },  // item 2
  { 0, 0, 120, 17 },   // item 3
  { 0, 20, 120, 42 },  // item 4
  { 0, 44, 120, 62 },  // item 5
  { 0, 66, 120, 84 }   // item 6
};

/* Private function prototypes ---------------------------------------- */
// Pick theme colors from current_mode (dark/light).
static inline bsp_display_color_t get_background_color(void);
static inline bsp_display_color_t get_foreground_color(void);

// Start periodic ticks for stopwatch (10 ms) or countdown (1 s).
static void tick_start(srv_display_tick_mode_t mode, uint32_t seconds);

// Stop and reset the periodic tick.
static void tick_stop(void);
static void tick_reset(void);

// Periodic callback owned by srv_task_scheduler.
// - Countdown: decrement and redraw each second; set flag at zero.
// - Stopwatch: accumulate 10 ms ticks and redraw.
static void task_tm_tick(void *arg);

// Format and draw HH:MM:SS centered.
static void draw_countdown_from_sec(uint32_t sec);

// Format and draw MM:SS.cc centered.
static void draw_stopwatch_from_ms(uint32_t ms);

// Swap small run/pause glyphs without touching the main area.
static inline void draw_icon_run(void);
static inline void draw_icon_pause(void);

// Convert H:M:S to total seconds.
static inline uint32_t hhmmss_to_sec(uint8_t h, uint8_t m, uint8_t s);

// Write centered text with bounds clamped to 128x64 then update screen.
static void srv_display_write_string_center_xy(uint8_t             cx,
                                               uint8_t             cy,
                                               const char         *str,
                                               bsp_display_font_t  font,
                                               bsp_display_color_t color);
// Convert alarm tone enum to readable text.
static const char *srv_alarm_tone_to_string(srv_user_config_alarm_tone_t tone);

/* Function definitions ----------------------------------------------- */

// Init screen
void srv_display_init(void)
{
  bsp_display_init();
  bsp_display_fill(get_background_color());
  bsp_display_update_screen();
  if (tick_task_id < 0)
    tick_task_id = srv_task_scheduler_task_add(task_tm_tick, NULL, 10u, 0u);
}
bool srv_display_tick_is_active(void)
{
  return srv_task_scheduler_task_is_running(tick_task_id);
}
bool srv_display_countdown_finished(void)
{
  return is_countdown_finished;
}
void srv_display_set_mode(srv_user_config_display_mode_t mode)
{
  current_mode = mode;
}

void srv_display_clear(void)
{
  bsp_display_fill(get_background_color());
}

// ITR Screen when start device
void srv_display_init_itr(void)
{
  // Draw ITR logo in the center
  srv_display_clear();
  bsp_display_draw_bitmap(ITR_LOGO_X1, ITR_LOGO_Y1, itr_logo, itr_logo_width, itr_logo_height,
                          get_foreground_color());
  bsp_display_update_screen();

  // Duration: 2 seconds
  bsp_delay(2000);

  // Remove logo
  bsp_display_fill_rectangle(ITR_LOGO_X1, ITR_LOGO_Y1, ITR_LOGO_X2, ITR_LOGO_Y2, get_background_color());
  bsp_display_update_screen();
}

void srv_display_clock(const bsp_rtc_time_t *time, const bsp_rtc_date_t *date)
{
  if (time == NULL || date == NULL)
  {
    return;
  }
  bsp_display_fill(get_background_color());

  char buf_time[9];   // HH:MM:SS \0
  char buf_date[20];  // WWW,' 'MMM' 'DD

  sprintf(buf_time, "%02d:%02d", time->hours, time->minutes);
  sprintf(buf_date, "%s, %s %d", weekday_str[date->weekday], month_str[date->month], date->day);

  bsp_display_fill_rectangle(22, 36, 100, 36, get_foreground_color());

  if (time->is_12h)
  {
    if (time->ampm)
    {
      srv_display_write_string_center_xy(115, 12, "PM", Font_6x8, get_foreground_color());
    }
    else
    {
      srv_display_write_string_center_xy(115, 12, "AM", Font_6x8, get_foreground_color());
    }
  }
  srv_display_write_string_center_xy(63, 20, buf_time, Font_16x24, get_foreground_color());
  srv_display_write_string_center_xy(63, 50, buf_date, Font_7x10, get_foreground_color());

  bsp_display_update_screen();
}

void srv_display_analog_clock(const ds1307_time_t *time, const ds1307_date_t *date)
{
  const int CX        = 42;
  const int CY        = 32;
  const int R         = 28;
  const int R_TICK_IN = 5;

  bsp_display_fill(get_background_color());
  bsp_display_draw_circle(CX, CY, R, get_foreground_color());
  bsp_display_fill_circle(CX, CY, 2, get_foreground_color());

  for (int deg = 0; deg < 360; deg += 30)
  {
    float rad = deg * (float) M_PI / 180.0f;
    int   x2  = (int) (CX + sinf(rad) * R);
    int   y2  = (int) (CY - cosf(rad) * R);
    int   x3  = (int) (CX + sinf(rad) * (R - R_TICK_IN));
    int   y3  = (int) (CY - cosf(rad) * (R - R_TICK_IN));
    bsp_display_line((uint8_t) x3, (uint8_t) y3, (uint8_t) x2, (uint8_t) y2, get_foreground_color());
  }

  bsp_display_set_cursor(CX - 5, CY - R + 3);
  bsp_display_write_string("12", Font_6x8, get_foreground_color());
  bsp_display_set_cursor(CX + R - 7, CY - 3);
  bsp_display_write_string("3", Font_6x8, get_foreground_color());
  bsp_display_set_cursor(CX - 3, CY + R - 7);
  bsp_display_write_string("6", Font_6x8, get_foreground_color());
  bsp_display_set_cursor(CX - R + 3, CY - 3);
  bsp_display_write_string("9", Font_6x8, get_foreground_color());

  if (time != NULL)
  {
    int h = time->hours % 12;
    int m = time->minutes;
    int s = time->seconds;

    float ang_s = s * 6.0f;
    float ang_m = m * 6.0f;
    float ang_h = h * 30.0f + (m * 0.5f);

    float rad_h = ang_h * (float) M_PI / 180.0f;
    float rad_m = ang_m * (float) M_PI / 180.0f;
    float rad_s = ang_s * (float) M_PI / 180.0f;
    int   x_h   = (int) (CX + sinf(rad_h) * (R - 10));
    int   y_h   = (int) (CY - cosf(rad_h) * (R - 10));
    int   x_m   = (int) (CX + sinf(rad_m) * (R - 5));
    int   y_m   = (int) (CY - cosf(rad_m) * (R - 5));
    int   x_s   = (int) (CX + sinf(rad_s) * (R - 2));
    int   y_s   = (int) (CY - cosf(rad_s) * (R - 2));
    bsp_display_line(CX, CY, (uint8_t) x_h, (uint8_t) y_h, get_foreground_color());
    bsp_display_line(CX, CY, (uint8_t) x_m, (uint8_t) y_m, get_foreground_color());
    bsp_display_line(CX, CY, (uint8_t) x_s, (uint8_t) y_s, get_foreground_color());
  }

  if (date != NULL)
  {
    const int RX = 80;
    const int RY = 18;

    const char *wstr = weekday_str[date->weekday];
    bsp_display_set_cursor(RX, RY - 12);
    bsp_display_write_string((char *) wstr, Font_6x8, get_foreground_color());

    char buf1[16];
    snprintf(buf1, sizeof(buf1), "%02u %s", date->day, month_str[date->month]);
    bsp_display_set_cursor(RX, RY);
    bsp_display_write_string(buf1, Font_6x8, get_foreground_color());

    char     buf2[16];
    unsigned year = (date->year < 100) ? (2000u + date->year) : (unsigned) date->year;
    snprintf(buf2, sizeof(buf2), "%u", year);
    bsp_display_set_cursor(RX, RY + 12);
    bsp_display_write_string(buf2, Font_6x8, get_foreground_color());
  }

  bsp_display_update_screen();
}

void srv_display_edit_clock(uint8_t mode, uint8_t index)
{
  /**
   * mode						index
   * 0 (digital)				0 (hour)
   * 							1 (minute)
   *
   * 							3 (month)
   * 							4 (day)
   * -------------------------------------
   * 1 (analog)				0 (weekday)
   * 							1 (day)
   * 							2 (month)
   * 							3 (year)
   */
  switch (mode)
  {
    // Digital Clock
  case (0):
    switch (index)
    {
    case (0):  // Hour
      bsp_display_fill_rectangle(23, 32, 53, 33, get_foreground_color());
      break;
    case (1):  // Minute
      bsp_display_fill_rectangle(70, 32, 100, 33, get_foreground_color());
      break;
    case (3):  // Month
      bsp_display_line(60, 55, 80, 55, get_foreground_color());
      break;
    case (4):  // Day
      bsp_display_line(88, 55, 100, 55, get_foreground_color());
      break;
    }
    break;
  // Analog
  case (1):
    switch (index)
    {
    case (2):  // Year
      bsp_display_line(80, 38, 103, 38, get_foreground_color());
      break;
    case (3):  // Month
      bsp_display_line(98, 26, 114, 26, get_foreground_color());
      break;
    case (4):  // Day
      bsp_display_line(80, 26, 90, 26, get_foreground_color());
      break;
    }
    break;
  }
  bsp_display_update_screen();
}

void srv_display_menu(uint8_t index)
{
  bsp_display_fill(get_background_color());

  if (index <= 2)
  {
    bsp_display_draw_bitmap(7, 5, menu_1, menu_1_width, menu_1_height, get_foreground_color());
  }
  else
  {
    bsp_display_draw_bitmap(5, 4, menu_2, menu_2_width, menu_2_height, get_foreground_color());
  }

  uint8_t base = (index <= 2) ? 0 : 3;
  uint8_t max  = (index <= 2) ? 2 : 6;
  for (uint8_t i = base; i <= max; i++)
  {
    const rect_t *r = &menu_rects[i];
    bsp_display_draw_rectangle(r->x1, r->y1, r->x2, r->y2, get_background_color());
  }

  const rect_t *sel = &menu_rects[index];
  bsp_display_draw_rectangle(sel->x1, sel->y1, sel->x2, sel->y2, get_foreground_color());

  bsp_display_update_screen();
}

void srv_display_stopwatch(void)
{
  sw_ms = 0u;
  srv_display_clear();
  draw_stopwatch_from_ms(0u);
  draw_icon_pause();
  bsp_display_update_screen();
}

void srv_display_stopwatch_mode(srv_display_stopwatch_mode_t mode)
{
  switch (mode)
  {
  case SRV_DISPLAY_STOPWATCH_MODE_START:
    tick_start(SRV_DISPLAY_TICK_SW, sw_ms);
    draw_icon_run();
    break;

  case SRV_DISPLAY_STOPWATCH_MODE_PAUSE:
    tick_stop();
    draw_stopwatch_from_ms(sw_ms);
    draw_icon_pause();
    break;

  case SRV_DISPLAY_STOPWATCH_MODE_RESET:
    /* về 00:00.00 */
    tick_reset();
    sw_ms = 0u;
    draw_stopwatch_from_ms(0u);
    draw_icon_pause();
    break;

  case SRV_DISPLAY_STOPWATCH_MODE_DONE:
    /* dừng và giữ giá trị hiện tại trên màn */
    tick_stop();
    draw_stopwatch_from_ms(sw_ms);
    draw_icon_pause();
    break;

  default: break;
  }

  bsp_display_update_screen();
}

void srv_display_countdown(uint8_t hours, uint8_t minutes, uint8_t seconds)
{
  uint32_t sec = hhmmss_to_sec(hours, minutes, seconds);
  cd_init_sec  = sec;
  cd_sec       = (int32_t) sec;

  bsp_display_fill(get_background_color());
  static int32_t cd_last_drawn = -1;
  if (cd_last_drawn != (int32_t) sec)
  {
    char buf_time[12];  // "HH:MM:SS"
    sprintf(buf_time, "%02u:%02u:%02u", hours, minutes, seconds);
    srv_display_write_string_center_xy(64, 24, buf_time, Font_16x24, get_foreground_color());
    draw_icon_pause();
    bsp_display_update_screen();
  }
}
void srv_display_countdown_direction(uint8_t index)
{
  // Select field
  switch (index)
  {
  case 2:  // Second
    bsp_display_draw_rectangle(98, 36, 125, 35, get_foreground_color());
    break;

  case 1:  // Minute
    bsp_display_draw_rectangle(50, 36, 78, 35, get_foreground_color());
    break;

  case 0:  // Hour
    bsp_display_draw_rectangle(0, 36, 28, 35, get_foreground_color());
    break;

  default: break;
  }
  bsp_display_update_screen();
}

void srv_display_countdown_mode(srv_display_countdown_mode_t mode)
{
  switch (mode)
  {
  case SRV_DISPLAY_COUNTDOWN_MODE_START:
    uint32_t start_from = (cd_sec > 0) ? (uint32_t) cd_sec : cd_init_sec;
    draw_icon_run();
    tick_start(SRV_DISPLAY_TICK_CD, start_from);
    break;
  case SRV_DISPLAY_COUNTDOWN_MODE_PAUSE:
    is_countdown_finished = false;
    tick_stop();
    /* Render current remaining time while paused */
    draw_countdown_from_sec((cd_sec > 0) ? (uint32_t) cd_sec : cd_init_sec);  // <— add
    draw_icon_pause();
    break;

  case SRV_DISPLAY_COUNTDOWN_MODE_RESET:
    tick_reset();
    cd_sec = (int32_t) cd_init_sec;
    draw_countdown_from_sec(cd_init_sec);
    draw_icon_pause();
    break;

  case SRV_DISPLAY_COUNTDOWN_MODE_DONE:
    tick_stop();
    cd_sec = 0;
    draw_countdown_from_sec(0u);
    draw_icon_pause();
    break;

  default: break;
  }

  bsp_display_update_screen();
}

void srv_display_countdown_presets(uint8_t presets[4][3])
{
  bsp_display_fill(get_background_color());

  // Draw preset
  for (uint8_t i = 0; i < 4; i++)
  {
    int x = START_X + 5;
    int y = START_Y + 4 + i * ROW_H;

    if (i == 0)
    {
      bsp_display_set_cursor(x, y);
      bsp_display_write_string("CUSTOM", Font_6x8, get_foreground_color());
    }
    else
    {
      char buf[12];
      snprintf(buf, sizeof(buf), "%02u:%02u:%02u", presets[i][0], presets[i][1], presets[i][2]);
      bsp_display_set_cursor(x, y);
      bsp_display_write_string(buf, Font_6x8, get_foreground_color());
    }
  }

  bsp_display_update_screen();
}

void srv_display_countdown_presets_direction(uint8_t index)
{
  static uint8_t old_index = 0;

  // Remove old highlight
  bsp_display_draw_rectangle(START_X, START_Y + old_index * ROW_H, 126, 17 + old_index * ROW_H,
                             get_background_color());

  // New highlight
  bsp_display_draw_rectangle(START_X, START_Y + index * ROW_H, 126, 17 + index * ROW_H,
                             get_foreground_color());

  old_index = index;
  bsp_display_update_screen();
}

void srv_display_alarm_item(const srv_user_config_alarm_t *a, int x, int y)
{
  if (!a)
    return;

  // Example: draw time HH:MM and a small status icon
  // NOTE: replace with your font/format as you like
  char buf[8];
  snprintf(buf, sizeof(buf), "%02u:%02u", a->hours, a->minutes);

  // time
  bsp_display_set_cursor(x, y);
  bsp_display_write_string(buf, Font_6x8, get_foreground_color());

  // status icon (example)
  // status==ON -> filled circle, OFF -> outline
  if (a->status)
  {
    bsp_display_fill_circle(x + 110, y + 3, 3, get_foreground_color());
  }
  else
  {
    bsp_display_fill_circle(x + 110, y + 3, 3, get_background_color());
    bsp_display_draw_circle(x + 110, y + 3, 3, get_foreground_color());
  }
}

void srv_display_alarm_list(const srv_user_config_alarm_t *alarms, size_t count)
{
  bsp_display_fill(get_background_color());

  if (alarms == NULL || count == 0)
  {
    bsp_display_set_cursor(START_X + 5, START_Y + 4);
    bsp_display_write_string("No alarms", Font_6x8, get_foreground_color());
    bsp_display_update_screen();
    return;
  }

  size_t total_pages = (count + MAX_PER_PAGE - 1) / MAX_PER_PAGE;
  if (current_page >= total_pages)
    current_page = total_pages - 1;

  size_t start = current_page * MAX_PER_PAGE;
  size_t end   = start + MAX_PER_PAGE;
  if (end > count)
    end = count;

  int x = START_X + 5;
  int y = START_Y + 4;

  // Alarm draw
  for (size_t i = start; i < end; ++i)
  {
    srv_display_alarm_item(&alarms[i], x, y + (int) (i - start) * ROW_H);
  }

  // 4 in a page ? => draw "+"
  if ((end - start) < MAX_PER_PAGE)
  {
    bsp_display_set_cursor(62, 52);
    bsp_display_write_string("+", Font_6x8, get_foreground_color());
    bsp_display_draw_circle(64, 55, 5, get_foreground_color());
  }

  bsp_display_update_screen();
}

void srv_display_alarm_direction(uint8_t index, const srv_user_config_alarm_t *alarms, size_t count)
{
  static uint8_t old_index = 0;

  size_t new_page = index / MAX_PER_PAGE;
  size_t old_page = old_index / MAX_PER_PAGE;

  size_t start = new_page * MAX_PER_PAGE;
  size_t end   = start + MAX_PER_PAGE;
  if (end > count)
    end = count;
  size_t items_in_page = end - start;
  bool   has_plus      = (items_in_page < MAX_PER_PAGE);
  size_t local_index   = index % MAX_PER_PAGE;
  size_t old_local     = old_index % MAX_PER_PAGE;

  if (has_plus && local_index > items_in_page)
  {
    local_index = items_in_page;  // "+"
  }

  if (new_page != old_page)
  {
    if (index == count)
    {
      // Clear full screen
      bsp_display_fill(get_background_color());

      // Draw "+"
      bsp_display_set_cursor(62, 52);
      bsp_display_fill_circle(64, 55, 5, get_foreground_color());
      bsp_display_write_string("+", Font_6x8, get_background_color());
      old_index = count;
    }
    else
    {
      current_page = new_page;
      srv_display_alarm_list(alarms, count);
    }
  }
  else
  {
    if (old_local < items_in_page)
    {
      bsp_display_draw_rectangle(START_X, START_Y + old_local * ROW_H, 126, 17 + old_local * ROW_H,
                                 get_background_color());
    }
    if (has_plus && old_local == items_in_page)
    {
      bsp_display_fill_circle(64, 55, 5, get_background_color());
      bsp_display_set_cursor(62, 52);
      bsp_display_write_string("+", Font_6x8, get_foreground_color());
      bsp_display_draw_circle(64, 55, 5, get_foreground_color());
    }
  }

  if (local_index < items_in_page)
  {
    // highlight alarm
    bsp_display_draw_rectangle(START_X, START_Y + local_index * ROW_H, 126, 17 + local_index * ROW_H,
                               get_foreground_color());
  }
  else if (has_plus && local_index == items_in_page)
  {
    // highlight "+"
    bsp_display_set_cursor(62, 52);
    bsp_display_fill_circle(64, 55, 5, get_foreground_color());
    bsp_display_write_string("+", Font_6x8, get_background_color());
  }

  old_index = index;
  bsp_display_update_screen();
}

void srv_display_alarm_toggle_icon(srv_user_config_alarm_t *alarms, size_t count, uint8_t index)
{
  if (!alarms || index >= count)
    return;

  // Toggle status
  alarms[index].status = (alarms[index].status == ALARM_ON) ? ALARM_OFF : ALARM_ON;

  size_t page = index / MAX_PER_PAGE;
  //	    size_t start  = page * MAX_PER_PAGE;
  size_t local = index % MAX_PER_PAGE;

  // If not the currently drawn page, redraw that page first
  if (page != current_page)
  {
    current_page = page;
    srv_display_alarm_list(alarms, count);
  }

  // Icon center position
  int x_icon = START_X + 5 + 110;
  int y_icon = START_Y + 4 + (int) local * ROW_H + 3;

  if (alarms[index].status == ALARM_ON)
  {
    bsp_display_fill_circle(x_icon, y_icon, 3, get_foreground_color());
  }
  else
  {
    bsp_display_fill_circle(x_icon, y_icon, 3, get_background_color());
    bsp_display_draw_circle(x_icon, y_icon, 3, get_foreground_color());
  }
  bsp_display_update_screen();
}

void srv_display_new_alarm_draw(uint8_t                      hours,
                                uint8_t                      minutes,
                                srv_user_config_alarm_tone_t tone,
                                uint8_t                      index)
{
  srv_display_clear();

  // HH::MM
  char buf_time[8];
  snprintf(buf_time, sizeof(buf_time), "%02u:%02u", hours, minutes);
  bsp_display_set_cursor(NEW_ALARM_TIME_X, NEW_ALARM_TIME_Y);
  bsp_display_write_string(buf_time, Font_16x24, get_foreground_color());

  // Tone
  bsp_display_set_cursor(NEW_ALARM_TONE_LABEL_X, NEW_ALARM_TONE_LABEL_Y);
  bsp_display_write_string("Tone: ", Font_6x8, get_foreground_color());

  // Tone name
  bsp_display_set_cursor(NEW_ALARM_TONE_NAME_X, NEW_ALARM_TONE_NAME_Y);
  bsp_display_write_string(srv_alarm_tone_to_string(tone), Font_6x8, get_foreground_color());

  // Init highlight
  srv_display_new_alarm_direction(index);
}

void srv_display_new_alarm_direction(uint8_t index)
{
  // Remove old highlight
  bsp_display_draw_rectangle(3, NEW_ALARM_TIME_Y - 7, 125, NEW_ALARM_TIME_Y + Font_16x24.height + 3,
                             get_background_color());
  bsp_display_draw_rectangle(3, 37, 125, 59, get_background_color());
  bsp_display_fill_rectangle(NEW_ALARM_TIME_X + 3 * Font_16x24.width,
                             NEW_ALARM_TIME_Y + Font_16x24.height + 1,
                             NEW_ALARM_TIME_X + 5 * Font_16x24.width - 1,
                             NEW_ALARM_TIME_Y + Font_16x24.height + 2, get_background_color());
  bsp_display_fill_rectangle(NEW_ALARM_TIME_X, NEW_ALARM_TIME_Y + Font_16x24.height + 1,
                             NEW_ALARM_TIME_X + 2 * Font_16x24.width - 1,
                             NEW_ALARM_TIME_Y + Font_16x24.height + 2, get_background_color());

  // New highlight
  switch (index)
  {
  case 4:  // Time zone
    bsp_display_draw_rectangle(3, NEW_ALARM_TIME_Y - 7, 125, NEW_ALARM_TIME_Y + Font_16x24.height + 3,
                               get_foreground_color());
    break;

  case 3:  // Tone zone
    bsp_display_draw_rectangle(3, 37, 125, 59, get_foreground_color());
    break;

  case 1:  // Minute
    bsp_display_fill_rectangle(NEW_ALARM_TIME_X + 3 * Font_16x24.width,
                               NEW_ALARM_TIME_Y + Font_16x24.height + 1,
                               NEW_ALARM_TIME_X + 5 * Font_16x24.width - 1,
                               NEW_ALARM_TIME_Y + Font_16x24.height + 2, get_foreground_color());
    break;

  case 0:  // Hour
    bsp_display_fill_rectangle(NEW_ALARM_TIME_X, NEW_ALARM_TIME_Y + Font_16x24.height + 1,
                               NEW_ALARM_TIME_X + 2 * Font_16x24.width - 1,
                               NEW_ALARM_TIME_Y + Font_16x24.height + 2, get_foreground_color());
    break;

  default: break;
  }

  bsp_display_update_screen();
}

void srv_display_alarm_icon(bool mode)
{
  // 1 -> Analog
  if (!mode)
  {
    bsp_display_draw_bitmap(2, 2, icon_alarm, icon_alarm_width, icon_alarm_height, get_foreground_color());
  }
  else
  {
    bsp_display_draw_bitmap(80, 43, icon_alarm, icon_alarm_width, icon_alarm_height, get_foreground_color());
  }
  bsp_display_update_screen();
}

void srv_display_alarm_notify(uint8_t hours, uint8_t minutes)
{
  srv_display_clear();

  // HH::MM
  char buf_time[8];
  snprintf(buf_time, sizeof(buf_time), "%02u:%02u", hours, minutes);

  bsp_display_set_cursor(25, 10);
  bsp_display_write_string(buf_time, Font_16x24, get_foreground_color());

  bsp_display_set_cursor(70, 40);
  bsp_display_write_string("Snooze", Font_6x8, get_foreground_color());
  bsp_display_set_cursor(80, 50);
  bsp_display_write_string("(3)", Font_6x8, get_foreground_color());

  bsp_display_set_cursor(27, 40);
  bsp_display_write_string("Stop", Font_6x8, get_foreground_color());
  bsp_display_set_cursor(29, 50);
  bsp_display_write_string("(1)", Font_6x8, get_foreground_color());

  bsp_display_update_screen();
}

void srv_display_index(int16_t                  temperature,
                       int16_t                  humidity,
                       int16_t                  dust_density,
                       int16_t                  aqi,
                       srv_display_index_mode_t mode)
{
  char buf_text[10];

  // Check AQI
  if (aqi <= 50)
    strcpy(buf_text, "Good");
  else if ((50 < aqi) && (aqi <= 100))
    strcpy(buf_text, "Moderate");
  else
    strcpy(buf_text, "Bad");

  char buf_humi[8];
  snprintf(buf_humi, sizeof(buf_humi), "%02u.%01u", humidity / 10, humidity % 10);

  char buf_aqi[8];
  snprintf(buf_aqi, sizeof(buf_aqi), "%d", aqi);

  switch (mode)
  {
  // Index 0: Temperature in C & Humidity
  case SRV_DISPLAY_INDEX_MODE_HUMI_TEMP_C:
    // Draw 1st frame
    srv_display_clear();
    bsp_display_draw_bitmap(0, 0, frame_index_temp_humid, frame_index_temp_humid_width,
                            frame_index_temp_humid_height, get_foreground_color());
    bsp_display_draw_bitmap(9, 8, icon_index_temperature, icon_index_temperature_width,
                            icon_index_temperature_height, get_foreground_color());
    bsp_display_draw_bitmap(8, 41, icon_index_humidity, icon_index_humidity_width, icon_index_humidity_height,
                            get_foreground_color());

    // Draw index
    // Temperature (C)
    bsp_display_set_cursor(50, 10);
    char buf_temp_c[8];
    snprintf(buf_temp_c, sizeof(buf_temp_c), "%02u.%01u", temperature / 10, temperature % 10);
    bsp_display_write_string(buf_temp_c, Font_11x18, get_foreground_color());

    // Humidity
    bsp_display_set_cursor(50, 38);
    bsp_display_write_string(buf_humi, Font_11x18, get_foreground_color());

    // Draw unit (C)
    bsp_display_draw_bitmap(100, 7, icon_index_oc, icon_index_oc_width, icon_index_oc_height,
                            get_foreground_color());

    // Draw %
    bsp_display_draw_bitmap(100, 39, icon_index_percentage, icon_index_percentage_width,
                            icon_index_percentage_height, get_foreground_color());

    bsp_display_update_screen();
    break;
  // Index 1: Temperature in F & Humidity
  case SRV_DISPLAY_INDEX_MODE_HUMI_TEMP_F:
    // Draw index
    // Temperature (F)
    bsp_display_set_cursor(50, 10);
    char buf_temp_f[8];
    snprintf(buf_temp_f, sizeof(buf_temp_f), "%02u.%01u", ((temperature * 9) / 5 + 320) / 10,
             ((temperature * 9) / 5 + 320) % 10);
    bsp_display_write_string(buf_temp_f, Font_11x18, get_foreground_color());

    // Humidity
    bsp_display_set_cursor(50, 38);
    bsp_display_write_string(buf_humi, Font_11x18, get_foreground_color());

    // Clear old unit (C)
    bsp_display_fill_rectangle(100, 7, 115, 24, get_background_color());

    // Draw unit (F)
    bsp_display_draw_bitmap(100, 7, icon_index_of, icon_index_of_width, icon_index_of_height,
                            get_foreground_color());
    bsp_display_update_screen();
    break;

  //	Index 2: Dust density in um/m3 & AQI
  case SRV_DISPLAY_INDEX_MODE_DUST_AQI:
    // Draw 2nd frame
    srv_display_clear();
    bsp_display_draw_bitmap(0, 0, frame_index_dust_aqi, frame_index_dust_aqi_width,
                            frame_index_dust_aqi_height, get_foreground_color());
    bsp_display_draw_bitmap(7, 5, icon_index_dust, icon_index_dust_width, icon_index_dust_height,
                            get_foreground_color());
    bsp_display_set_cursor(7, 44);
    bsp_display_write_string("AQI", Font_6x8, get_foreground_color());

    // Draw index
    // Dust density (ug)
    bsp_display_set_cursor(36, 4);
    char buf_dust_ug[8];
    snprintf(buf_dust_ug, sizeof(buf_dust_ug), "%02u.%01u", dust_density / 10, dust_density % 10);
    bsp_display_write_string(buf_dust_ug, Font_11x18, get_foreground_color());

    // AQI
    srv_display_write_string_center_xy(78, 42, buf_aqi, Font_11x18, get_foreground_color());

    // Unit (ug)
    bsp_display_draw_bitmap(96, 8, icon_index_ugm3, icon_index_ugm3_width, icon_index_ugm3_height,
                            get_foreground_color());

    // Evaluate text
    srv_display_write_string_center_xy(78, 55, buf_text, Font_6x8, get_foreground_color());
    bsp_display_update_screen();
    break;

  default: break;
  }
}

void srv_display_setting(srv_user_config_t *config,
                         uint8_t            snooze_level,
                         uint8_t            sample_level,
                         uint8_t            sensitive_level)
{
  srv_display_clear();
  // Draw icon
  bsp_display_draw_bitmap(3, 3, icon_alarm, icon_alarm_width, icon_alarm_height, get_foreground_color());
  bsp_display_draw_bitmap(3, 27, icon_setting_sampling, icon_setting_sampling_width,
                          icon_setting_sampling_height, get_foreground_color());
  bsp_display_draw_bitmap(5, 50, icon_setting_sensity, icon_setting_sensity_width,
                          icon_setting_sensity_height, get_foreground_color());
  bsp_display_draw_bitmap(104, 3, icon_setting_screen_mode, icon_setting_screen_mode_width,
                          icon_setting_screen_mode_height, get_foreground_color());
  bsp_display_draw_bitmap(104, 46, icon_setting_reset, icon_setting_reset_width, icon_setting_reset_height,
                          get_foreground_color());
  if (config->clock_mode == CLOCK_MODE_ANALOG)
  {
    bsp_display_draw_bitmap(104, 26, icon_setting_clock_mode_analog, icon_setting_clock_mode_analog_width,
                            icon_setting_clock_mode_analog_height, get_foreground_color());
  }
  else
  {
    bsp_display_draw_bitmap(104, 24, icon_setting_clock_mode_digital, icon_setting_clock_mode_digital_width,
                            icon_setting_clock_mode_digital_height, get_foreground_color());
  }

  // Draw progress bar depend on input
  // Snooze level
  switch (snooze_level)
  {
  case 0:
  {
    bsp_display_draw_bitmap(20, 5, frame_setting_progress_bar_33, frame_setting_progress_bar_33_width,
                            frame_setting_progress_bar_33_height, get_foreground_color());
    break;
  }
  case 1:
  {
    bsp_display_draw_bitmap(20, 5, frame_setting_progress_bar_66, frame_setting_progress_bar_66_width,
                            frame_setting_progress_bar_66_height, get_foreground_color());
    break;
  }
  case 2:
  {
    bsp_display_draw_bitmap(20, 5, frame_setting_progress_bar_99, frame_setting_progress_bar_99_width,
                            frame_setting_progress_bar_99_height, get_foreground_color());
    break;
  }
  default: break;
  }

  // Sample level
  switch (sample_level)
  {
  case 0:
  {
    bsp_display_draw_bitmap(20, 27, frame_setting_progress_bar_33, frame_setting_progress_bar_33_width,
                            frame_setting_progress_bar_33_height, get_foreground_color());
    break;
  }
  case 1:
  {
    bsp_display_draw_bitmap(20, 27, frame_setting_progress_bar_66, frame_setting_progress_bar_66_width,
                            frame_setting_progress_bar_66_height, get_foreground_color());
    break;
  }
  case 2:
  {
    bsp_display_draw_bitmap(20, 27, frame_setting_progress_bar_99, frame_setting_progress_bar_99_width,
                            frame_setting_progress_bar_99_height, get_foreground_color());
    break;
  }
  default: break;
  }

  // Sensitive level
  switch (sensitive_level)
  {
  case 0:
  {
    bsp_display_draw_bitmap(20, 50, frame_setting_progress_bar_33, frame_setting_progress_bar_33_width,
                            frame_setting_progress_bar_33_height, get_foreground_color());
    break;
  }
  case 1:
  {
    bsp_display_draw_bitmap(20, 50, frame_setting_progress_bar_66, frame_setting_progress_bar_66_width,
                            frame_setting_progress_bar_66_height, get_foreground_color());
    break;
  }
  case 2:
  {
    bsp_display_draw_bitmap(20, 50, frame_setting_progress_bar_99, frame_setting_progress_bar_99_width,
                            frame_setting_progress_bar_99_height, get_foreground_color());
    break;
  }
  default: break;
  }

  // Snooze value
  char buf_snooze[8];
  snprintf(buf_snooze, sizeof(buf_snooze), "%02um", config->snooze_time);
  bsp_display_set_cursor(63, 6);
  bsp_display_write_string(buf_snooze, Font_6x8, get_foreground_color());

  // Sampling value
  char buf_sampling[8];
  snprintf(buf_sampling, sizeof(buf_sampling), "%02us", config->sampling.sampling_time_ms / 1000);
  bsp_display_set_cursor(63, 28);
  bsp_display_write_string(buf_sampling, Font_6x8, get_foreground_color());

  // Sensitive value
  char buf_sensitive[8];
  snprintf(buf_sensitive, sizeof(buf_sensitive), "%02u", config->sampling.sensitive_of_filter);
  bsp_display_set_cursor(63, 51);
  bsp_display_write_string(buf_sensitive, Font_6x8, get_foreground_color());

  bsp_display_update_screen();
}

void srv_display_setting_direction(uint8_t index)
{
  // Snooze
  uint8_t x1_1 = 0;
  uint8_t y1_1 = 0;
  uint8_t x1_2 = 98;
  uint8_t y1_2 = 19;

  // Sample
  uint8_t x2_1 = 0;
  uint8_t y2_1 = 21;
  uint8_t x2_2 = 98;
  uint8_t y2_2 = 40;

  // Sensitive
  uint8_t x3_1 = 0;
  uint8_t y3_1 = 45;
  uint8_t x3_2 = 98;
  uint8_t y3_2 = 63;

  // Screen mode
  uint8_t x4_1 = 101;
  uint8_t y4_1 = 0;
  uint8_t x4_2 = 122;
  uint8_t y4_2 = 21;

  // Clock mode
  uint8_t x5_1 = 102;
  uint8_t y5_1 = 22;
  uint8_t x5_2 = 122;
  uint8_t y5_2 = 42;

  // Default setting
  uint8_t x6_1 = 102;
  uint8_t y6_1 = 44;
  uint8_t x6_2 = 122;
  uint8_t y6_2 = 63;

  switch (index)
  {
  case 0:  // Snooze time
  {
    // Remove old frames (2 & 6)
    bsp_display_draw_rectangle(x2_1, y2_1, x2_2, y2_2, get_background_color());
    bsp_display_draw_rectangle(x6_1, y6_1, x6_2, y6_2, get_background_color());

    // New frame
    bsp_display_draw_rectangle(x1_1, y1_1, x1_2, y1_2, get_foreground_color());
    break;
  }
  case 1:  // Sampling
  {
    // Remove old frames (1 & 3)
    bsp_display_draw_rectangle(x1_1, y1_1, x1_2, y1_2, get_background_color());
    bsp_display_draw_rectangle(x3_1, y3_1, x3_2, y3_2, get_background_color());

    // New frame
    bsp_display_draw_rectangle(x2_1, y2_1, x2_2, y2_2, get_foreground_color());
    break;
  }
  case 2:  // Sensitive
  {
    // Remove old frames (2 & 4)
    bsp_display_draw_rectangle(x2_1, y2_1, x2_2, y2_2, get_background_color());
    bsp_display_draw_rectangle(x4_1, y4_1, x4_2, y4_2, get_background_color());

    // New frame
    bsp_display_draw_rectangle(x3_1, y3_1, x3_2, y3_2, get_foreground_color());
    break;
  }
  case 3:  // Screen mode
  {
    // Remove old frames (3 & 5)
    bsp_display_draw_rectangle(x3_1, y3_1, x3_2, y3_2, get_background_color());
    bsp_display_draw_rectangle(x5_1, y5_1, x5_2, y5_2, get_background_color());

    // New frame
    bsp_display_draw_rectangle(x4_1, y4_1, x4_2, y4_2, get_foreground_color());
    break;
  }
  case 4:  // Clock mode
  {
    // Remove old frames (4 & 6)
    bsp_display_draw_rectangle(x4_1, y4_1, x4_2, y4_2, get_background_color());
    bsp_display_draw_rectangle(x6_1, y6_1, x6_2, y6_2, get_background_color());

    // New frame
    bsp_display_draw_rectangle(x5_1, y5_1, x5_2, y5_2, get_foreground_color());
    break;
  }
  case 5:  // Default setting
  {
    // Remove old frames (5 & 1)
    bsp_display_draw_rectangle(x5_1, y5_1, x5_2, y5_2, get_background_color());
    bsp_display_draw_rectangle(x1_1, y1_1, x1_2, y1_2, get_background_color());

    // New frame
    bsp_display_draw_rectangle(x6_1, y6_1, x6_2, y6_2, get_foreground_color());
    break;
  }
  default: break;
  }
  bsp_display_update_screen();
}

void srv_display_pong(void)
{
  srv_display_clear();
  // Logo Pong game
  bsp_display_draw_bitmap(36, 7, frame_pong_logo, frame_pong_logo_width, frame_pong_logo_height,
                          get_foreground_color());
  bsp_display_update_screen();
  bsp_delay(2000);
  srv_display_clear();
  // Menu
  bsp_display_draw_bitmap(0, 0, frame_pong_menu, frame_pong_menu_width, frame_pong_menu_height,
                          get_foreground_color());

  bsp_display_update_screen();
}

void srv_display_pong_direction(uint8_t index)
{
  // Singleplayer
  if (index == 0)
  {
    // Delete old frame
    bsp_display_draw_rectangle(24, 44, 104, 59, get_background_color());
    // New
    bsp_display_draw_rectangle(24, 30, 104, 45, get_foreground_color());
  }
  // Multiplayer
  else if (index == 1)
  {
    bsp_display_draw_rectangle(24, 30, 104, 45, get_background_color());
    // New
    bsp_display_draw_rectangle(24, 44, 104, 59, get_foreground_color());
  }

  bsp_display_update_screen();
}

void srv_display_pong_scores(uint8_t left_score, uint8_t right_score)
{
  srv_display_clear();
  bsp_display_draw_bitmap(0, 0, frame_pong_score, frame_pong_score_width, frame_pong_score_height,
                          get_foreground_color());

  char buf_pong_score[10];
  snprintf(buf_pong_score, sizeof(buf_pong_score), "%01u - %01u", left_score, right_score);
  srv_display_write_string_center_xy(64, 36, buf_pong_score, Font_11x18, get_foreground_color());
}

void srv_display_pong_score_1P(uint16_t hit)
{
  srv_display_clear();
  bsp_display_draw_bitmap(0, 0, frame_pong_score_1P, frame_pong_score_1P_width, frame_pong_score_1P_height,
                          get_foreground_color());

  char buf_pong_score_1P[10];
  snprintf(buf_pong_score_1P, sizeof(buf_pong_score_1P), "%02u", hit);
  srv_display_write_string_center_xy(64, 36, buf_pong_score_1P, Font_11x18, get_foreground_color());
}

void srv_display_pong_pause(void)
{
  srv_display_clear();
  bsp_display_draw_bitmap(6, 10, frame_pong_pause, frame_pong_pause_width, frame_pong_pause_height,
                          get_foreground_color());
  bsp_display_update_screen();
}

void srv_display_pong_win_p1(void)
{
  srv_display_clear();
  bsp_display_draw_bitmap(0, 0, frame_pong_win_p1, frame_pong_win_p1_width, frame_pong_win_p1_height,
                          get_foreground_color());
  bsp_display_update_screen();
}

void srv_display_pong_win_p2(void)
{
  srv_display_clear();
  bsp_display_draw_bitmap(0, 0, frame_pong_win_p2, frame_pong_win_p2_width, frame_pong_win_p2_height,
                          get_foreground_color());
  bsp_display_update_screen();
}

void srv_display_write_string_center_xy(uint8_t             center_x,
                                        uint8_t             center_y,
                                        const char         *str,
                                        bsp_display_font_t  font,
                                        bsp_display_color_t color)
{
  uint8_t  text_h = font.height;
  uint16_t str_w  = strlen(str) * font.width;

  int16_t x_pos = (int16_t) center_x - (str_w / 2);
  int16_t y_pos = (int16_t) center_y - (text_h / 2);

  if (x_pos < 0)
    x_pos = 0;
  if (y_pos < 0)
    y_pos = 0;
  if (x_pos > (128 - str_w))
    x_pos = 128 - str_w;
  if (y_pos > (64 - text_h))
    y_pos = 64 - text_h;

  bsp_display_set_cursor(x_pos, y_pos);
  bsp_display_write_string((char *) str, font, color);
  bsp_display_update_screen();
}

static void tick_start(srv_display_tick_mode_t mode, uint32_t seconds)
{
  tick_mode = mode;

  if (mode == SRV_DISPLAY_TICK_SW)
  {
    (void) srv_task_scheduler_task_set_period(tick_task_id, 10u);
  }
  else
  {  // TM_CD
    cd_sec = (int32_t) seconds;
    (void) srv_task_scheduler_task_set_period(tick_task_id, 1000u);
  }

  srv_task_scheduler_task_reset(tick_task_id);
  srv_task_scheduler_task_run_now(tick_task_id);
  srv_task_scheduler_task_start(tick_task_id);
}

static void tick_stop(void)
{
  srv_task_scheduler_task_stop(tick_task_id);
}

static void tick_reset(void)
{
  if (tick_mode == SRV_DISPLAY_TICK_SW)
  {
    sw_ms = 0u;
  }
  else
  {  // SRV_DISPLAY_TICK_SW
    cd_sec = (int32_t) cd_init_sec;
  }
  srv_task_scheduler_task_reset(tick_task_id);
}

static void task_tm_tick(void *arg)
{
  (void) arg;

  if (tick_mode == SRV_DISPLAY_TICK_CD)
  {
    if (cd_sec > 0)
    {
      cd_sec--;
      draw_countdown_from_sec((uint32_t) cd_sec);
    }
    else
    {
      // hết giờ
      tick_stop();
      is_countdown_finished = true;
    }
  }
  else if (tick_mode == SRV_DISPLAY_TICK_SW)
  {
    sw_ms += 10;
    draw_stopwatch_from_ms((uint32_t) sw_ms);
  }
}

static void draw_countdown_from_sec(uint32_t sec)
{
  uint8_t h = (uint8_t) (sec / 3600u);
  uint8_t m = (uint8_t) ((sec % 3600u) / 60u);
  uint8_t s = (uint8_t) (sec % 60u);

  char buf_time[10];  // "HH:MM:SS"
  snprintf(buf_time, sizeof(buf_time), "%02u:%02u:%02u", h, m, s);

  srv_display_write_string_center_xy(64, 24, buf_time, Font_16x24, get_foreground_color());
  bsp_display_update_screen();
}

static void draw_stopwatch_from_ms(uint32_t ms)
{
  uint32_t cs = (ms / 10u) % 100u;  // centiseconds
  uint32_t s  = (ms / 1000u) % 60u;
  uint32_t m  = ms / 60000u;

  char buf[12];  // "MM:SS.cc" + '\0' = 9 ký tự
  snprintf(buf, sizeof(buf), "%02lu:%02lu.%02lu", (unsigned long) m, (unsigned long) s, (unsigned long) cs);

  srv_display_write_string_center_xy(64, 24, buf, Font_16x24, get_foreground_color());
  bsp_display_update_screen();
}

static inline void draw_icon_run(void)
{
  bsp_display_fill_rectangle(55, 39, 70, 55, get_background_color());
  bsp_display_draw_bitmap(55, 39, icon_run, icon_run_width, icon_run_height, get_foreground_color());
}

static inline void draw_icon_pause(void)
{
  bsp_display_fill_rectangle(55, 39, 70, 55, get_background_color());
  bsp_display_draw_bitmap(55, 39, icon_pause, icon_pause_width, icon_pause_height, get_foreground_color());
}

static inline uint32_t hhmmss_to_sec(uint8_t h, uint8_t m, uint8_t s)
{
  return (uint32_t) h * 3600u + (uint32_t) m * 60u + (uint32_t) s;
}
static const char *srv_alarm_tone_to_string(srv_user_config_alarm_tone_t tone)
{
  if (tone >= ALARM_TONE_1 && tone <= ALARM_TONE_3)
  {
    return alarm_tone_names[tone];
  }
  return "Unknown";
}
static inline bsp_display_color_t get_background_color(void)
{
  return (current_mode == DISPLAY_MODE_DARK) ? BLACK : WHITE;
}
static inline bsp_display_color_t get_foreground_color(void)
{
  return (current_mode == DISPLAY_MODE_DARK) ? WHITE : BLACK;
}

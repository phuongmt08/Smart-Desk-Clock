/**
 * @file       srv_graph.c
 * @copyright  Copyright (C) 2019 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-09-03
 * @author     Tai Tran
 *
 * @brief      Graph Drawing Service Implementation
 *
 * @details    Provides functionality for rendering sensor data graphs
 *             on the OLED display. Supports different graph types,
 *              7.5-minute scaling on X-axis, min/max
 *             auto-scaling on Y-axis, and scope/zoom selection.
 *
 * @note       - Requires sensor data provided by srv_sensor_manager
 *             - Uses BSP display functions for rendering
 *             - Maintains internal buffer of graph points
 */

/* Includes ----------------------------------------------------------- */
#include "srv_graph.h"

#include "srv_display.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Public enumerate/structure ----------------------------------------- */
/* Not used */

/* Private enumerate/structure ---------------------------------------- */
/* Not used */

/* Public macros ------------------------------------------------------ */
/* Not used */

/* Private macros ----------------------------------------------------- */
/* Not used */

/* Private types ------------------------------------------------------ */
typedef struct
{
  uint32_t ts;
  int      idx;
} ts_idx_t;

/* Public variables --------------------------------------------------- */

/* Private variables -------------------------------------------------- */
static bsp_flash_data_sensor_t s_graph_data[GRAPH_NUM_POINTS];
static bool                    s_is_initialized     = false;
static uint8_t                 s_valid_points_count = 0;
static srv_graph_scope_t       s_last_scope         = SRV_GRAPH_SCOPE_12H;
static uint8_t                 s_sub_range_hours = 0;  // zoom hours: 0 = full scope from head, >0 = tail zoom
static ssd1306_color_t         graph_get_background_color(void);
static ssd1306_color_t         graph_get_foreground_color(void);

/* Private function prototypes ---------------------------------------- */
static void  srv_graph_find_min_max_over_indices(srv_graph_type_t graph_type,
                                                 const int       *indices,
                                                 int              count,
                                                 float           *min_val,
                                                 float           *max_val);
static float srv_graph_get_point_value(srv_graph_type_t graph_type, uint8_t index);
static void  srv_graph_float_to_string(float value, char *buffer);
static int   srv_graph_build_sorted_indices_by_time(int      *out_indices,
                                                    int       max_n,
                                                    uint32_t *min_ts_out,
                                                    uint32_t *max_ts_out);

/* Public function definitions ---------------------------------------- */
void srv_graph_init(void)
{
  if (s_is_initialized)
    return;
  memset(s_graph_data, 0, sizeof(s_graph_data));
  s_is_initialized     = true;
  s_valid_points_count = 0;
  s_last_scope         = SRV_GRAPH_SCOPE_12H;
  s_sub_range_hours    = 0;
}

uint32_t                 out_count;
bsp_flash_data_sensor_t *srv_graph_update_data(srv_sensor_manager_t *mgr,
                                               uint32_t              now_ts,
                                               srv_graph_scope_t     scope,
                                               uint8_t               sub_range_hours)
{
  s_last_scope      = scope;
  s_sub_range_hours = sub_range_hours;

  // Calculate max points needed for this scope
  const uint8_t points_per_hour = GRAPH_NUM_POINTS / 12;
  uint8_t       max_points      = points_per_hour * (uint8_t) scope;

  // Duration in seconds based on scope
  uint32_t duration_sec = (uint32_t) scope * 3600U;

  out_count                  = 0;
  srv_sensor_status_t status = srv_sensor_manager_read_flash(mgr, now_ts, duration_sec, s_graph_data,
                                                             max_points,  // only fetch enough for scope
                                                             &out_count);
  if (status == SRV_SENSOR_OK && out_count > 0)
  {
    s_valid_points_count = (out_count > max_points) ? max_points : (uint8_t) out_count;
  }
  else
  {
    s_valid_points_count = 0;
    memset(s_graph_data, 0, sizeof(s_graph_data));
  }
  return (s_valid_points_count > 0) ? s_graph_data : NULL;
}

void srv_graph_draw(srv_graph_type_t graph_type)
{
  if (!s_is_initialized)
    return;

  const uint8_t x = 10;
  const uint8_t y = 10;
  const uint8_t w = 108;
  const uint8_t h = 46;

  const ssd1306_color_t fg = graph_get_foreground_color();
  const ssd1306_color_t bg = graph_get_background_color();

  bsp_display_fill(bg);

  //    if (s_valid_points_count == 0) {
  //        bsp_display_update_screen();
  //        return;
  //    }

  // Sampling: 12h = 96 pts → 8 pts/hour
  const uint8_t points_per_hour  = GRAPH_NUM_POINTS / 12;
  const uint8_t max_scope_points = points_per_hour * (uint8_t) s_last_scope;

  // Sort indices theo timestamp
  int      indices[GRAPH_NUM_POINTS];
  uint32_t global_min_ts = 0, global_max_ts = 0;
  int      sorted_count =
    srv_graph_build_sorted_indices_by_time(indices, s_valid_points_count, &global_min_ts, &global_max_ts);
  if (sorted_count <= 0)
  {
    bsp_display_update_screen();
    return;
  }

  // Calculate number of points to draw
  int     need_points;
  uint8_t start_hour_label;
  uint8_t end_hour_label = (uint8_t) s_last_scope;

  if (s_sub_range_hours > (uint8_t) s_last_scope)
  {
    s_sub_range_hours = (uint8_t) s_last_scope;
  }
  if (s_sub_range_hours == 0)
  {
    need_points      = max_scope_points;
    start_hour_label = 0;
  }
  else
  {
    int zoom_points = points_per_hour * s_sub_range_hours;
    if (zoom_points > max_scope_points)
      zoom_points = max_scope_points;
    need_points      = zoom_points;
    start_hour_label = (uint8_t) (s_last_scope - s_sub_range_hours);
  }

  if (need_points > sorted_count)
    need_points = sorted_count;

  // Slice data
  int slice_begin, slice_end;
  if (s_sub_range_hours == 0)
  {
    slice_begin = 0;
    slice_end   = need_points;
  }
  else
  {
    slice_end   = sorted_count;
    slice_begin = sorted_count - need_points;
    if (slice_begin < 0)
      slice_begin = 0;
  }

  // Min/max Y
  float min_val, max_val;
  srv_graph_find_min_max_over_indices(graph_type, indices + slice_begin, (slice_end - slice_begin), &min_val,
                                      &max_val);

  // Draw axis
  bsp_display_line(x, y + h, x + w, y + h, fg);
  bsp_display_line(x, y, x, y + h, fg);

  char tmp[12];
  srv_graph_float_to_string(max_val, tmp);
  bsp_display_set_cursor(x - 10, y);
  bsp_display_write_string(tmp, Font_6x8, fg);

  srv_graph_float_to_string(min_val, tmp);
  bsp_display_set_cursor(x - 10, y + h - 8);
  bsp_display_write_string(tmp, Font_6x8, fg);

  // X labels
  char start_str[10], end_str[10];
  sprintf(start_str, "%dh", start_hour_label);
  sprintf(end_str, "%dh", end_hour_label);
  bsp_display_set_cursor(x, y + h - 2);
  bsp_display_write_string(start_str, Font_6x8, fg);
  bsp_display_set_cursor(x + w - 12, y + h - 2);
  bsp_display_write_string(end_str, Font_6x8, fg);

  int   total_slots = points_per_hour * (int) s_last_scope;
  float slot_width  = (float) w / (float) (total_slots - 1);

  int16_t prev_x = -1, prev_y = -1;
  for (int k = slice_begin; k < slice_end; ++k)
  {
    int i = indices[k];
    if (s_graph_data[i].timestamp == 0)
      continue;

    float val = srv_graph_get_point_value(graph_type, (uint8_t) i);

    // Slot index theo vị trí dữ liệu trong slice
    int slot_index = k - slice_begin;
    if (slot_index >= total_slots)
      slot_index = total_slots - 1;

    uint16_t cx = x + (uint16_t) (slot_index * slot_width);

    // Scale Y
    float fy;
    if (fabsf(max_val - min_val) < 1e-6f)
    {
      fy = y + h / 2.0f;
    }
    else
    {
      float ratio = (val - min_val) / (max_val - min_val);
      fy          = y + h - 1 - ratio * (h - 1);
    }
    uint8_t cy = (uint8_t) (fy + 0.5f);
    if (cy < y)
      cy = y;
    if (cy > y + h - 1)
      cy = y + h - 1;

    // Connect line
    if (prev_x != -1 && prev_y != -1)
    {
      bsp_display_line(prev_x, prev_y, cx, cy, fg);
    }

    bsp_display_draw_circle(cx, cy, 1, fg);

    prev_x = cx;
    prev_y = cy;
  }

  bsp_display_update_screen();
}

float srv_graph_get_max_value(srv_graph_type_t graph_type)
{
  float min_val = FLT_MAX, max_val = -FLT_MAX;
  bool  found = false;
  for (int i = 0; i < s_valid_points_count; ++i)
  {
    if (s_graph_data[i].timestamp == 0)
      continue;
    float v = srv_graph_get_point_value(graph_type, (uint8_t) i);
    if (!found)
    {
      min_val = max_val = v;
      found             = true;
    }
    else
    {
      if (v < min_val)
        min_val = v;
      if (v > max_val)
        max_val = v;
    }
  }
  return found ? max_val : 0.0f;
}

float srv_graph_get_min_value(srv_graph_type_t graph_type)
{
  float min_val = FLT_MAX, max_val = -FLT_MAX;
  bool  found = false;
  for (int i = 0; i < s_valid_points_count; ++i)
  {
    if (s_graph_data[i].timestamp == 0)
      continue;
    float v = srv_graph_get_point_value(graph_type, (uint8_t) i);
    if (!found)
    {
      min_val = max_val = v;
      found             = true;
    }
    else
    {
      if (v < min_val)
        min_val = v;
      if (v > max_val)
        max_val = v;
    }
  }
  return found ? min_val : 0.0f;
}

void srv_graph_clear_data(void)
{
  s_valid_points_count = 0;
  memset(s_graph_data, 0, sizeof(s_graph_data));
}

/* Private function definitions --------------------------------------- */
static float srv_graph_get_point_value(srv_graph_type_t graph_type, uint8_t index)
{
  switch (graph_type)
  {
  case SRV_GRAPH_TYPE_PM25: return (float) s_graph_data[index].pm25 / 10.0f;
  case SRV_GRAPH_TYPE_TEMPERATURE: return (float) s_graph_data[index].temperature / 10.0f;
  case SRV_GRAPH_TYPE_HUMIDITY: return (float) s_graph_data[index].humidity / 10.0f;
  default: return 0.0f;
  }
}

static void srv_graph_float_to_string(float value, char *buffer)
{
  int ip = (int) value;
  if (value == (float) ip)
  {
    sprintf(buffer, "%d", ip);
  }
  else
  {
    int dp = (int) ((value - ip) * 10);
    if (dp < 0)
      dp = -dp;
    sprintf(buffer, "%d.%d", ip, dp);
  }
}

static int cmp_ts_idx_asc(const void *a, const void *b)
{
  const ts_idx_t *pa = (const ts_idx_t *) a;
  const ts_idx_t *pb = (const ts_idx_t *) b;
  if (pa->ts < pb->ts)
    return -1;
  if (pa->ts > pb->ts)
    return 1;
  return (pa->idx - pb->idx);
}

static int srv_graph_build_sorted_indices_by_time(int      *out_indices,
                                                  int       max_n,
                                                  uint32_t *min_ts_out,
                                                  uint32_t *max_ts_out)
{
  ts_idx_t tmp[GRAPH_NUM_POINTS];
  int      n      = 0;
  uint32_t min_ts = UINT32_MAX, max_ts = 0;

  for (int i = 0; i < s_valid_points_count && n < max_n; ++i)
  {
    uint32_t ts = s_graph_data[i].timestamp;
    if (ts == 0)
      continue;
    tmp[n].ts  = ts;
    tmp[n].idx = i;
    if (ts < min_ts)
      min_ts = ts;
    if (ts > max_ts)
      max_ts = ts;
    ++n;
  }

  if (n <= 0)
  {
    if (min_ts_out)
      *min_ts_out = 0;
    if (max_ts_out)
      *max_ts_out = 0;
    return 0;
  }

  qsort(tmp, n, sizeof(ts_idx_t), cmp_ts_idx_asc);

  for (int i = 0; i < n; ++i)
  {
    out_indices[i] = tmp[i].idx;
  }

  if (min_ts_out)
    *min_ts_out = min_ts;
  if (max_ts_out)
    *max_ts_out = max_ts;
  return n;
}

static void srv_graph_find_min_max_over_indices(srv_graph_type_t graph_type,
                                                const int       *indices,
                                                int              count,
                                                float           *min_val,
                                                float           *max_val)
{
  *min_val   = FLT_MAX;
  *max_val   = -FLT_MAX;
  bool found = false;

  for (int k = 0; k < count; ++k)
  {
    int i = indices[k];
    if (s_graph_data[i].timestamp == 0)
      continue;
    float v = srv_graph_get_point_value(graph_type, (uint8_t) i);
    if (!found)
    {
      *min_val = *max_val = v;
      found               = true;
    }
    else
    {
      if (v < *min_val)
        *min_val = v;
      if (v > *max_val)
        *max_val = v;
    }
  }

  if (!found)
  {
    *min_val = 0.0f;
    *max_val = 0.0f;
  }
  else
  {
    *min_val = floorf(*min_val);
    *max_val = ceilf(*max_val);
  }
}

static ssd1306_color_t graph_get_background_color(void)
{
  return Black;
}

static ssd1306_color_t graph_get_foreground_color(void)
{
  return White;
}

/* End of file -------------------------------------------------------- */

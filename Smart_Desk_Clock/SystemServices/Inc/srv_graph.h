/**
 * @file       srv_graph.h
 * @copyright  Copyright (C) 2019 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-09-03
 * @author     Tai Tran
 *
 * @brief      Graph Drawing Service Header
 *
 * @details    Provides interface for rendering sensor data graphs on the OLED display.
 *             Supports multiple graph types, time scope selection, zooming, and
 *             automatic Y-axis scaling. Works with data provided by the sensor
 *             manager service and relies on BSP display functions.
 *
 * @note       - Requires periodic update of data from flash storage
 *             - Designed for use with SSD1306-based OLED displays
 */

#ifndef __SRV_GRAPH_H__
#define __SRV_GRAPH_H__

/* Includes ----------------------------------------------------------- */
#include "bsp_display.h"
#include "mw_fonts.h"
#include "srv_sensor_manager.h"

#include <stdbool.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
// Number of fixed data points in the buffer
#define GRAPH_NUM_POINTS      96

// Time gap threshold for not drawing lines (450s ~ 7.5 minutes, suitable for 12h/96 points)
#define GAP_THRESHOLD_SECONDS 450

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Time scope for graph display
 */
typedef enum
{
  SRV_GRAPH_SCOPE_12H = 12,
  SRV_GRAPH_SCOPE_6H  = 6,
  SRV_GRAPH_SCOPE_1H  = 1,
} srv_graph_scope_t;

/**
 * @enum GraphType
 * @brief Enumerates possible graph types.
 */
typedef enum
{
  SRV_GRAPH_TYPE_TEMPERATURE,
  SRV_GRAPH_TYPE_HUMIDITY,
  SRV_GRAPH_TYPE_PM25,
} srv_graph_type_t;

/* Private enumerate/structure ---------------------------------------- */
/* Not used */

/* Public macros ------------------------------------------------------ */
/* Not used */

/* Private macros ----------------------------------------------------- */
/* Not used */

/* Public variables --------------------------------------------------- */
/* Not used */

/* Private variables -------------------------------------------------- */
/* Not used */

/* Public function prototypes ----------------------------------------- */

/**
 * @brief Initialize the graph functionality.
 */
void srv_graph_init(void);

/**
 * @brief Update data from flash with scope and optional sub_range_hours (zoom).
 * @param[in] mgr Sensor manager instance.
 * @param[in] now_ts Current epoch time (seconds).
 * @param[in] scope Time range of the graph (12h, 6h, 1h).
 * @param[in] sub_range_hours Zoom range inside scope (0 = full scope).
 * @return Pointer to the updated sensor data array, or NULL if failed.
 */
bsp_flash_data_sensor_t *srv_graph_update_data(srv_sensor_manager_t *mgr,
                                               uint32_t              now_ts,
                                               srv_graph_scope_t     scope,
                                               uint8_t               sub_range_hours);

/**
 * @brief Draw the graph on the screen with default coordinates and size.
 * @param[in] graph_type Type of graph to draw.
 * @param[in] color Color of the graph line.
 */
void srv_graph_draw(srv_graph_type_t graph_type);

/**
 * @brief Get the maximum value in the graph data array.
 * @param[in] graph_type Type of graph to check.
 * @return Maximum value.
 */
float srv_graph_get_max_value(srv_graph_type_t graph_type);

/**
 * @brief Get the minimum value in the graph data array.
 * @param[in] graph_type Type of graph to check.
 * @return Minimum value.
 */
float srv_graph_get_min_value(srv_graph_type_t graph_type);

/**
 * @brief Clear all data to redraw the graph from scratch.
 */
void srv_graph_clear_data(void);

/* Private function prototypes ---------------------------------------- */
/* Not used */

#endif  // __SRV_GRAPH_H__

/* End of file -------------------------------------------------------- */

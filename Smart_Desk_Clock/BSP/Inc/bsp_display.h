/**
 * @file       bsp_display.h
 * @copyright
 * @license
 * @version    1.0.0
 * @date	   2025-8-7
 * @author     Bach Pham
 * @author     Chinh Nguyen
 * @author     Tai Tran
 * @author     Phuong Mai
 * @brief  Display Abstraction Layer for SSD1306 OLED
 *
 *			   This file provides a board support abstraction layer (BSP) for
 *             drawing graphics and text on SSD1306-based OLED displays.
 *
 *             It extends low-level display operations by offering functions to
 *             draw pixels, characters, strings, lines, rectangles, circles,
 *             arcs, and bitmaps. Font rendering with proportional/monospaced
 *             support is included via the `bsp_display_font_t` structure.
 *
 *             The drawing operations rely on `ssd1306.h` and provide a
 *             higher-level, user-friendly API for rendering UI elements.
 *
 * @note       Requires SSD1306 initialization prior to use.
 *             Designed for STM32 using HAL I2C. Default handle is `hi2c1`.
 *
 * @example
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __BSP_DISPLAY_H__
#define __BSP_DISPLAY_H__

/* Includes ----------------------------------------------------------- */

#include "ssd1306.h"
#include "stm32f4xx_hal.h"

#include <_ansi.h>
#include <stddef.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
/* Public enumerate/structure ----------------------------------------- */

typedef enum
{
  BLACK = 0x00,
  WHITE = 0x01
} bsp_display_color_t;

// Struct to store transformations
typedef struct
{
  uint8_t x;
  uint8_t y;
} bsp_display_vertex_t;

/** Font */
typedef struct
{
  const uint8_t         width;      /**< Font width in pixels */
  const uint8_t         height;     /**< Font height in pixels */
  const uint16_t *const data;       /**< Pointer to font data array */
  const uint8_t *const  char_width; /**< Proportional character width in pixels (NULL for monospaced) */
} bsp_display_font_t;

/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */
/* Public function prototypes ----------------------------------------- */

void bsp_display_init(void);

void bsp_display_fill(bsp_display_color_t color);

void bsp_display_update_screen(void);

void bsp_display_draw_pixel(uint8_t x, uint8_t y, bsp_display_color_t color);
/**
 * @brief Draws a single pixel at the specified coordinates.
 *
 * @param x      X coordinate of the pixel
 * @param y      Y coordinate of the pixel
 * @param color  Pixel color (Black or White)
 */

char bsp_display_write_char(char ch, bsp_display_font_t Font, bsp_display_color_t color);
/**
 * @brief Renders a single character on the OLED display.
 *
 * @param ch     Character to be drawn
 * @param Font   Font configuration
 * @param color  Font color (Black or White)
 * @return       The written character
 */

char bsp_display_write_string(const char *str, const bsp_display_font_t Font, bsp_display_color_t color);
/**
 * @brief Writes a string of characters on the OLED display.
 *
 * @param str    Pointer to null-terminated string
 * @param Font   Font configuration
 * @param color  Font color (Black or White)
 * @return       Last character written
 */

void bsp_display_set_cursor(uint8_t x, uint8_t y);
/**
 * @brief Sets the current cursor position for text rendering.
 *
 * @param x  X coordinate
 * @param y  Y coordinate
 */

void bsp_display_line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bsp_display_color_t color);
/**
 * @brief Draws a straight line between two points.
 *
 * @param x1     Starting point X coordinate
 * @param y1     Starting point Y coordinate
 * @param x2     Ending point X coordinate
 * @param y2     Ending point Y coordinate
 * @param color  Line color (Black or White)
 */

void bsp_display_draw_arc(uint8_t             x,
                          uint8_t             y,
                          uint8_t             radius,
                          uint16_t            start_angle,
                          uint16_t            sweep,
                          bsp_display_color_t color);
/**
 * @brief Draws an arc (partial circle) on the OLED display.
 *
 * @param x           X coordinate of circle center
 * @param y           Y coordinate of circle center
 * @param radius      Radius of the arc
 * @param start_angle Starting angle in degrees
 * @param sweep       Arc length in degrees
 * @param color       Arc color (Black or White)
 */

void bsp_display_draw_arc_with_radius_line(uint8_t             x,
                                           uint8_t             y,
                                           uint8_t             radius,
                                           uint16_t            start_angle,
                                           uint16_t            sweep,
                                           bsp_display_color_t color);
/**
 * @brief Draws an arc with a radius line from the center.
 *
 * @param x           X coordinate of circle center
 * @param y           Y coordinate of circle center
 * @param radius      Radius of the arc
 * @param start_angle Starting angle in degrees
 * @param sweep       Arc length in degrees
 * @param color       Arc color (Black or White)
 */

void bsp_display_draw_circle(uint8_t par_x, uint8_t par_y, uint8_t par_r, bsp_display_color_t color);
/**
 * @brief Draws an empty circle outline.
 *
 * @param par_x   X coordinate of circle center
 * @param par_y   Y coordinate of circle center
 * @param par_r   Radius of the circle
 * @param color   Circle color (Black or White)
 */

void bsp_display_fill_circle(uint8_t par_x, uint8_t par_y, uint8_t par_r, bsp_display_color_t par_color);
/**
 * @brief Draws a filled circle.
 *
 * @param par_x     X coordinate of circle center
 * @param par_y     Y coordinate of circle center
 * @param par_r     Radius of the circle
 * @param par_color Fill color (Black or White)
 */

void bsp_display_poly_line(const bsp_display_vertex_t *par_vertex,
                           uint16_t                    par_size,
                           bsp_display_color_t         color);
/**
 * @brief Draws a connected series of lines between given vertices.
 *
 * @param par_vertex Pointer to an array of vertex coordinates
 * @param par_size   Number of vertices
 * @param color      Line color (Black or White)
 */

void bsp_display_draw_rectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bsp_display_color_t color);
/**
 * @brief Draws an empty rectangle outline.
 *
 * @param x1     X coordinate of top-left corner
 * @param y1     Y coordinate of top-left corner
 * @param x2     X coordinate of bottom-right corner
 * @param y2     Y coordinate of bottom-right corner
 * @param color  Rectangle color (Black or White)
 */

void bsp_display_fill_rectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bsp_display_color_t color);
/**
 * @brief Draws a filled rectangle.
 *
 * @param x1     X coordinate of top-left corner
 * @param y1     Y coordinate of top-left corner
 * @param x2     X coordinate of bottom-right corner
 * @param y2     Y coordinate of bottom-right corner
 * @param color  Fill color (Black or White)
 */

ssd1306_error_t bsp_display_invert_rectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
/**
 * @brief Inverts the color of all pixels within a rectangle (including border).
 *
 * @param x1 X coordinate of top-left corner
 * @param y1 Y coordinate of top-left corner
 * @param x2 X coordinate of bottom-right corner
 * @param y2 Y coordinate of bottom-right corner
 * @return   SSD1306_Error_t Status code
 */

void bsp_display_draw_bitmap(uint8_t              x,
                             uint8_t              y,
                             const unsigned char *bitmap,
                             uint8_t              w,
                             uint8_t              h,
                             bsp_display_color_t  color);
/**
 * @brief Draws a monochrome bitmap image.
 *
 * @param x       X coordinate of top-left corner
 * @param y       Y coordinate of top-left corner
 * @param bitmap  Pointer to bitmap data array
 * @param w       Width of bitmap in pixels
 * @param h       Height of bitmap in pixels
 * @param color   Draw color (Black or White)
 */

#endif  // __BSP_SSD1306_H__

/* End of file -------------------------------------------------------- */

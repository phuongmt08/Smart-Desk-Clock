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

/* Includes ----------------------------------------------------------- */
#include "bsp_display.h"

#include "ssd1306.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>  // For memcpy

/* Private defines ---------------------------------------------------- */
/* Private enumerate/structure ---------------------------------------- */
/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
/* Private variables -------------------------------------------------- */
/* Private function prototypes ---------------------------------------- */
/* Function definitions ----------------------------------------------- */

/*
 * Draw one pixel in the screenbuffer
 * X => X Coordinate
 * Y => Y Coordinate
 * color => Pixel color
 */

void bsp_display_init(void)
{
  ssd1306_init();
}

void bsp_display_fill(bsp_display_color_t color)
{
  ssd1306_fill(color);
}

void bsp_display_update_screen(void)
{
  ssd1306_update_screen();
}

void bsp_display_draw_pixel(uint8_t x, uint8_t y, bsp_display_color_t color)
{
  if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT)
  {
    // Don't write outside the buffer
    return;
  }

  // Draw in the right color
  if (color == WHITE)
  {
    ssd1306_buffer[x + (y / 8) * SSD1306_WIDTH] |= 1 << (y % 8);
  }
  else
  {
    ssd1306_buffer[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
  }
}

/*
 * Draw 1 char to the screen buffer
 * ch       => char om weg te schrijven
 * Font     => Font waarmee we gaan schrijven
 * color    => Black or White
 */
char bsp_display_write_char(char ch, bsp_display_font_t Font, bsp_display_color_t color)
{
  uint32_t i, b, j;

  // Check if character is valid
  if (ch < 32 || ch > 126)
    return 0;

  // Char width is not equal to font width for proportional font
  const uint8_t char_width = Font.char_width ? Font.char_width[ch - 32] : Font.width;
  // Check remaining space on current line
  if (SSD1306_WIDTH < (ssd1306.CurrentX + char_width) || SSD1306_HEIGHT < (ssd1306.CurrentY + Font.height))
  {
    // Not enough space on current line
    return 0;
  }

  // Use the font to write
  for (i = 0; i < Font.height; i++)
  {
    b = Font.data[(ch - 32) * Font.height + i];
    for (j = 0; j < char_width; j++)
    {
      if ((b << j) & 0x8000)
      {
        bsp_display_draw_pixel(ssd1306.CurrentX + j, (ssd1306.CurrentY + i), (bsp_display_color_t) color);
      }
      else
      {
        bsp_display_draw_pixel(ssd1306.CurrentX + j, (ssd1306.CurrentY + i), (bsp_display_color_t) !color);
      }
    }
  }

  // The current space is now taken
  ssd1306.CurrentX += char_width;

  // Return written char for validation
  return ch;
}

/* Write full string to screenbuffer */
char bsp_display_write_string(const char *str, const bsp_display_font_t Font, bsp_display_color_t color)
{
  while (*str)
  {
    if (bsp_display_write_char(*str, Font, color) != *str)
    {
      // Char could not be written
      return *str;
    }
    str++;
  }

  // Everything ok
  return *str;
}

/* Position the cursor */
void bsp_display_set_cursor(uint8_t x, uint8_t y)
{
  ssd1306.CurrentX = x;
  ssd1306.CurrentY = y;
}

/* Draw line by Bresenhem's algorithm */
void bsp_display_line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bsp_display_color_t color)
{
  int32_t deltaX = abs(x2 - x1);
  int32_t deltaY = abs(y2 - y1);
  int32_t signX  = ((x1 < x2) ? 1 : -1);
  int32_t signY  = ((y1 < y2) ? 1 : -1);
  int32_t error  = deltaX - deltaY;
  int32_t error2;

  bsp_display_draw_pixel(x2, y2, color);

  while ((x1 != x2) || (y1 != y2))
  {
    bsp_display_draw_pixel(x1, y1, color);
    error2 = error * 2;
    if (error2 > -deltaY)
    {
      error -= deltaY;
      x1 += signX;
    }

    if (error2 < deltaX)
    {
      error += deltaX;
      y1 += signY;
    }
  }
  return;
}

/* Draw polyline */
void bsp_display_poly_line(const bsp_display_vertex_t *par_vertex,
                           uint16_t                    par_size,
                           bsp_display_color_t         color)
{
  uint16_t i;
  if (par_vertex == NULL)
  {
    return;
  }

  for (i = 1; i < par_size; i++)
  {
    bsp_display_line(par_vertex[i - 1].x, par_vertex[i - 1].y, par_vertex[i].x, par_vertex[i].y, color);
  }

  return;
}

/* Convert Degrees to Radians */
static float bsp_display_deg_to_rad(float par_deg)
{
  return par_deg * (3.14f / 180.0f);
}

/* Normalize degree to [0;360] */
static uint16_t bsp_display_normalize_to_0_360(uint16_t par_deg)
{
  uint16_t loc_angle;
  if (par_deg <= 360)
  {
    loc_angle = par_deg;
  }
  else
  {
    loc_angle = par_deg % 360;
    loc_angle = (loc_angle ? loc_angle : 360);
  }
  return loc_angle;
}

/*
 * DrawArc. Draw angle is beginning from 4 quart of trigonometric circle (3pi/2)
 * start_angle in degree
 * sweep in degree
 */
void bsp_display_draw_arc(uint8_t             x,
                          uint8_t             y,
                          uint8_t             radius,
                          uint16_t            start_angle,
                          uint16_t            sweep,
                          bsp_display_color_t color)
{
  static const uint8_t CIRCLE_APPROXIMATION_SEGMENTS = 36;
  float                approx_degree;
  uint32_t             approx_segments;
  uint8_t              xp1, xp2;
  uint8_t              yp1, yp2;
  uint32_t             count;
  uint32_t             loc_sweep;
  float                rad;

  loc_sweep = bsp_display_normalize_to_0_360(sweep);

  count           = (bsp_display_normalize_to_0_360(start_angle) * CIRCLE_APPROXIMATION_SEGMENTS) / 360;
  approx_segments = (loc_sweep * CIRCLE_APPROXIMATION_SEGMENTS) / 360;
  approx_degree   = loc_sweep / (float) approx_segments;
  while (count < approx_segments)
  {
    rad = bsp_display_deg_to_rad(count * approx_degree);
    xp1 = x + (int8_t) (sinf(rad) * radius);
    yp1 = y + (int8_t) (cosf(rad) * radius);
    count++;
    if (count != approx_segments)
    {
      rad = bsp_display_deg_to_rad(count * approx_degree);
    }
    else
    {
      rad = bsp_display_deg_to_rad(loc_sweep);
    }
    xp2 = x + (int8_t) (sinf(rad) * radius);
    yp2 = y + (int8_t) (cosf(rad) * radius);
    bsp_display_line(xp1, yp1, xp2, yp2, color);
  }

  return;
}

/*
 * Draw arc with radius line
 * Angle is beginning from 4 quart of trigonometric circle (3pi/2)
 * start_angle: start angle in degree
 * sweep: finish angle in degree
 */
void bsp_display_draw_arc_with_radius_line(uint8_t             x,
                                           uint8_t             y,
                                           uint8_t             radius,
                                           uint16_t            start_angle,
                                           uint16_t            sweep,
                                           bsp_display_color_t color)
{
  const uint32_t CIRCLE_APPROXIMATION_SEGMENTS = 36;
  float          approx_degree;
  uint32_t       approx_segments;
  uint8_t        xp1;
  uint8_t        xp2 = 0;
  uint8_t        yp1;
  uint8_t        yp2 = 0;
  uint32_t       count;
  uint32_t       loc_sweep;
  float          rad;

  loc_sweep = bsp_display_normalize_to_0_360(sweep);

  count           = (bsp_display_normalize_to_0_360(start_angle) * CIRCLE_APPROXIMATION_SEGMENTS) / 360;
  approx_segments = (loc_sweep * CIRCLE_APPROXIMATION_SEGMENTS) / 360;
  approx_degree   = loc_sweep / (float) approx_segments;

  rad                   = bsp_display_deg_to_rad(count * approx_degree);
  uint8_t first_point_x = x + (int8_t) (sinf(rad) * radius);
  uint8_t first_point_y = y + (int8_t) (cosf(rad) * radius);
  while (count < approx_segments)
  {
    rad = bsp_display_deg_to_rad(count * approx_degree);
    xp1 = x + (int8_t) (sinf(rad) * radius);
    yp1 = y + (int8_t) (cosf(rad) * radius);
    count++;
    if (count != approx_segments)
    {
      rad = bsp_display_deg_to_rad(count * approx_degree);
    }
    else
    {
      rad = bsp_display_deg_to_rad(loc_sweep);
    }
    xp2 = x + (int8_t) (sinf(rad) * radius);
    yp2 = y + (int8_t) (cosf(rad) * radius);
    bsp_display_line(xp1, yp1, xp2, yp2, color);
  }

  // Radius line
  bsp_display_line(x, y, first_point_x, first_point_y, color);
  bsp_display_line(x, y, xp2, yp2, color);
  return;
}

/* Draw circle by Bresenhem's algorithm */
void bsp_display_draw_circle(uint8_t par_x, uint8_t par_y, uint8_t par_r, bsp_display_color_t par_color)
{
  int32_t x   = -par_r;
  int32_t y   = 0;
  int32_t err = 2 - 2 * par_r;
  int32_t e2;

  if (par_x >= SSD1306_WIDTH || par_y >= SSD1306_HEIGHT)
  {
    return;
  }

  do
  {
    bsp_display_draw_pixel(par_x - x, par_y + y, par_color);
    bsp_display_draw_pixel(par_x + x, par_y + y, par_color);
    bsp_display_draw_pixel(par_x + x, par_y - y, par_color);
    bsp_display_draw_pixel(par_x - x, par_y - y, par_color);
    e2 = err;

    if (e2 <= y)
    {
      y++;
      err = err + (y * 2 + 1);
      if (-x == y && e2 <= x)
      {
        e2 = 0;
      }
    }

    if (e2 > x)
    {
      x++;
      err = err + (x * 2 + 1);
    }
  } while (x <= 0);

  return;
}

/* Draw filled circle. Pixel positions calculated using Bresenham's algorithm */
void bsp_display_fill_circle(uint8_t par_x, uint8_t par_y, uint8_t par_r, bsp_display_color_t par_color)
{
  int32_t x   = -par_r;
  int32_t y   = 0;
  int32_t err = 2 - 2 * par_r;
  int32_t e2;

  if (par_x >= SSD1306_WIDTH || par_y >= SSD1306_HEIGHT)
  {
    return;
  }

  do
  {
    for (uint8_t _y = (par_y + y); _y >= (par_y - y); _y--)
    {
      for (uint8_t _x = (par_x - x); _x >= (par_x + x); _x--)
      {
        bsp_display_draw_pixel(_x, _y, par_color);
      }
    }

    e2 = err;
    if (e2 <= y)
    {
      y++;
      err = err + (y * 2 + 1);
      if (-x == y && e2 <= x)
      {
        e2 = 0;
      }
    }

    if (e2 > x)
    {
      x++;
      err = err + (x * 2 + 1);
    }
  } while (x <= 0);

  return;
}

/* Draw a rectangle */
void bsp_display_draw_rectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bsp_display_color_t color)
{
  bsp_display_line(x1, y1, x2, y1, color);
  bsp_display_line(x2, y1, x2, y2, color);
  bsp_display_line(x2, y2, x1, y2, color);
  bsp_display_line(x1, y2, x1, y1, color);

  return;
}

/* Draw a filled rectangle */
void bsp_display_fill_rectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, bsp_display_color_t color)
{
  uint8_t x_start = ((x1 <= x2) ? x1 : x2);
  uint8_t x_end   = ((x1 <= x2) ? x2 : x1);
  uint8_t y_start = ((y1 <= y2) ? y1 : y2);
  uint8_t y_end   = ((y1 <= y2) ? y2 : y1);

  for (uint8_t y = y_start; (y <= y_end) && (y < SSD1306_HEIGHT); y++)
  {
    for (uint8_t x = x_start; (x <= x_end) && (x < SSD1306_WIDTH); x++)
    {
      bsp_display_draw_pixel(x, y, color);
    }
  }
  return;
}

ssd1306_error_t bsp_display_invert_rectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2)
{
  if ((x2 >= SSD1306_WIDTH) || (y2 >= SSD1306_HEIGHT))
  {
    return SSD1306_ERR;
  }
  if ((x1 > x2) || (y1 > y2))
  {
    return SSD1306_ERR;
  }
  uint32_t i;
  if ((y1 / 8) != (y2 / 8))
  {
    /* if rectangle doesn't lie on one 8px row */
    for (uint32_t x = x1; x <= x2; x++)
    {
      i = x + (y1 / 8) * SSD1306_WIDTH;
      ssd1306_buffer[i] ^= 0xFF << (y1 % 8);
      i += SSD1306_WIDTH;
      for (; i < x + (y2 / 8) * SSD1306_WIDTH; i += SSD1306_WIDTH)
      {
        ssd1306_buffer[i] ^= 0xFF;
      }
      ssd1306_buffer[i] ^= 0xFF >> (7 - (y2 % 8));
    }
  }
  else
  {
    /* if rectangle lies on one 8px row */
    const uint8_t mask = (0xFF << (y1 % 8)) & (0xFF >> (7 - (y2 % 8)));
    for (i = x1 + (y1 / 8) * SSD1306_WIDTH; i <= (uint32_t) x2 + (y2 / 8) * SSD1306_WIDTH; i++)
    {
      ssd1306_buffer[i] ^= mask;
    }
  }
  return SSD1306_OK;
}

/* Draw a bitmap */
void bsp_display_draw_bitmap(uint8_t              x,
                             uint8_t              y,
                             const unsigned char *bitmap,
                             uint8_t              w,
                             uint8_t              h,
                             bsp_display_color_t  color)
{
  int16_t byteWidth = (w + 7) / 8;  // Bitmap scanline pad = whole byte
  uint8_t byte      = 0;

  if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT)
  {
    return;
  }

  for (uint8_t j = 0; j < h; j++, y++)
  {
    for (uint8_t i = 0; i < w; i++)
    {
      if (i & 7)
      {
        byte <<= 1;
      }
      else
      {
        byte = (*(const unsigned char *) (&bitmap[j * byteWidth + i / 8]));
      }

      if (byte & 0x80)
      {
        bsp_display_draw_pixel(x + i, y, color);
      }
    }
  }
  return;
}
/* Private definitions ----------------------------------------------- */
/* End of file -------------------------------------------------------- */

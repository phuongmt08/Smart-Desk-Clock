/**
 * @file       mw_fonts.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-09-03
 * @author     Bach Pham
 * @author     Tai Tran
 *
 * @brief      Font extern declarations for SSD1306 display driver.
 *
 * @note       Provides external font objects used in the Smart Desk Clock project.
 * @example    mw_fonts.c
 *             Defines actual font data arrays.
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __SSD1306_FONTS_H__
#define __SSD1306_FONTS_H__

/* Includes ----------------------------------------------------------- */
#include "bsp_display.h"

/* Public variables --------------------------------------------------- */
#ifdef SSD1306_INCLUDE_FONT_6x8
extern const bsp_display_font_t Font_6x8;
#endif
#ifdef SSD1306_INCLUDE_FONT_7x10
extern const bsp_display_font_t Font_7x10;
#endif
#ifdef SSD1306_INCLUDE_FONT_11x18
extern const bsp_display_font_t Font_11x18;
#endif
#ifdef SSD1306_INCLUDE_FONT_16x26
extern const bsp_display_font_t Font_16x26;
#endif
#ifdef SSD1306_INCLUDE_FONT_16x24
extern const bsp_display_font_t Font_16x24;
#endif
#ifdef SSD1306_INCLUDE_FONT_16x15
extern const bsp_display_font_t Font_16x15;
#endif

#endif  // __SSD1306_FONTS_H__
/* End of file -------------------------------------------------------- */

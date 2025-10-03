/**
 * @file       ssd1306.h
 * @copyright
 * @license
 * @version    1.0.0
 * @date	   2025-8-7
 * @author     Bach Pham
 * @author     Chinh Nguyen
 * @author     Tai Tran
 * @author     Phuong Mai
 * @brief  SSD1306 OLED Display Driver
 *
 * 				This driver provides a simple interface to control SSD1306-based
 * 				OLED displays using I2C communication. It includes functions to
 * 				initialize the display, write text and graphics, clear the screen,
 * 				and control basic display parameters such as contrast and display ON/OFF.
 *
 * 				Supports multiple font sizes and optional features like screen
 * 				mirroring and inverse color.
 *
 *
 * @note       Designed for STM32 using HAL I2C. Default I2C handle is hi2c1.
 *             Modify `SSD1306_I2C_PORT` macro to change I2C instance.
 * @example
 */
/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __SSD1306_H
#define __SSD1306_H
/* Includes ----------------------------------------------------------- */
#include <stddef.h>
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
#define SSD1306_I2C_PORT       hi2c1
#define SSD1306_I2C_ADDR       (0x3C << 1)

/* Optional: screen mirroring */
// #define SSD1306_MIRROR_VERT
// #define SSD1306_MIRROR_HORIZ

/* Optional: inverse color */
// #define SSD1306_INVERSE_COLOR

#define SSD1306_WIDTH          128
#define SSD1306_HEIGHT         64

#define SSD1306_BUFFER_SIZE    (SSD1306_WIDTH * SSD1306_HEIGHT / 8)

#define SSD1306_X_OFFSET_LOWER 2
#define SSD1306_X_OFFSET_UPPER 0

/* Optional: X Offset if needed */
// #define SSD1306_X_OFFSET

// Font Includes
#define SSD1306_INCLUDE_FONT_6x8
#define SSD1306_INCLUDE_FONT_7x10
#define SSD1306_INCLUDE_FONT_11x18
#define SSD1306_INCLUDE_FONT_16x24
#define SSD1306_INCLUDE_FONT_16x26
#define SSD1306_INCLUDE_FONT_16x15

/* Public enumerate/structure ----------------------------------------- */

typedef enum
{
  Black = 0x00,
  White = 0x01
} ssd1306_color_t;

typedef enum
{
  SSD1306_OK  = 0x00,
  SSD1306_ERR = 0x01
} ssd1306_error_t;

typedef struct
{
  uint16_t CurrentX;
  uint16_t CurrentY;
  uint8_t  Initialized;
  uint8_t  DisplayOn;
} ssd1306_t;

typedef struct
{
  const uint8_t         width;      /**< Font width in pixels */
  const uint8_t         height;     /**< Font height in pixels */
  const uint16_t *const data;       /**< Pointer to font data array */
  const uint8_t *const  char_width; /**< Proportional character width in pixels (NULL for monospaced) */
} ssd1306_font_t;

/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */
extern ssd1306_t ssd1306;
extern uint8_t   ssd1306_buffer[SSD1306_BUFFER_SIZE];
/* Public function prototypes ----------------------------------------- */
/**
 * @brief Resets the SSD1306 display via hardware or software reset sequence.
 */
void ssd1306_reset(void);

/**
 * @brief Sends a single command byte to the SSD1306 controller.
 *
 * @param byte  Command byte to send
 */
void ssd1306_write_command(uint8_t byte);

/**
 * @brief Sends a block of data bytes to the SSD1306 controller.
 *
 * @param buffer     Pointer to the data buffer
 * @param buff_size  Number of bytes to send
 */
void ssd1306_write_data(uint8_t *buffer, size_t buff_size);

/**
 * @brief Fills the internal display buffer with specified data.
 *
 * @param buf  Pointer to data buffer to copy from
 * @param len  Number of bytes to copy
 * @return     SSD1306_Error_t status code
 */
ssd1306_error_t ssd1306_fill_buffer(uint8_t *buf, uint32_t len);

/**
 * @brief Initializes the SSD1306 display and prepares it for use.
 */
void ssd1306_init(void);

/**
 * @brief Fills the entire screen with a single color (Black or White).
 *
 * @param color  Fill color
 */
void ssd1306_fill(ssd1306_color_t color);

/**
 * @brief Updates the OLED display with the contents of the internal buffer.
 */
void ssd1306_update_screen(void);

/**
 * @brief Turns the display ON or OFF without clearing buffer.
 *
 * @param on  1 to turn ON, 0 to turn OFF
 */
void ssd1306_set_display_on(const uint8_t on);

/**
 * @brief Sets the contrast level of the OLED display.
 *
 * @param value  Contrast value (0–255)
 */
void ssd1306_set_contrast(const uint8_t value);

/**
 * @brief Gets the current display ON/OFF state.
 *
 * @return  1 if display is ON, 0 if OFF
 */
uint8_t ssd1306_get_display_on();

uint8_t ssd1306_is_busy(void);

#endif /* __SSD1306_H */

/* End of file -------------------------------------------------------- */

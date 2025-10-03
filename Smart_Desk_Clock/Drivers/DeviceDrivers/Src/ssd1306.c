/**
 * @file       ssd1306.c
 * @copyright
 * @license
 * @version    1.0.0
 * @date       2025-8-7
 * @author     Bach Pham
 * @author     Chinh Nguyen
 * @author     Tai Tran
 * @author     Phuong Mai
 * @brief  SSD1306 OLED Display Driver
 *
 *             This driver provides a simple interface to control SSD1306-based
 *             OLED displays using I2C communication. It includes functions to
 *             initialize the display, write text and graphics, clear the screen,
 *             and control basic display parameters such as contrast and display ON/OFF.
 *
 *             Supports multiple font sizes and optional features like screen
 *             mirroring and inverse color.
 *
 *
 * @note       Designed for STM32 using HAL I2C. Default I2C handle is hi2c1.
 *             Modify `SSD1306_I2C_PORT` macro to change I2C instance.
 * @example
 */

/* Includes ----------------------------------------------------------- */
#include "ssd1306.h"

#include "i2c.h"

#include <string.h>  // For memcpy
/* Private defines ---------------------------------------------------- */
/* SSD1306 command set (complete and readable) */
#define SSD1306_CMD_SET_CONTRAST          0x81u

#define SSD1306_CMD_ENTIRE_DISPLAY_RESUME 0xA4u
#define SSD1306_CMD_ENTIRE_DISPLAY_ON     0xA5u

#define SSD1306_CMD_NORMAL_DISPLAY        0xA6u
#define SSD1306_CMD_INVERT_DISPLAY        0xA7u

#define SSD1306_CMD_DISPLAY_OFF           0xAEu
#define SSD1306_CMD_DISPLAY_ON            0xAFu

/* Addressing mode */
#define SSD1306_CMD_SET_MEMORY_MODE       0x20u
#define SSD1306_MEMMODE_HORIZONTAL        0x00u
#define SSD1306_MEMMODE_VERTICAL          0x01u
#define SSD1306_MEMMODE_PAGE              0x10u

/* Column / page addressing (for horizontal/vertical modes) */
#define SSD1306_CMD_COLUMN_ADDR           0x21u
#define SSD1306_CMD_PAGE_ADDR             0x22u

/* Page addressing helpers */
#define SSD1306_CMD_SET_PAGE_START        0xB0u /* + page (0..7) */
#define SSD1306_CMD_SET_LOW_COLUMN        0x00u /* + low nibble (0..15) */
#define SSD1306_CMD_SET_HIGH_COLUMN       0x10u /* + high nibble (0..15) */

/* Hardware config */
#define SSD1306_CMD_SET_START_LINE        0x40u /* + line (0..63) */
#define SSD1306_CMD_SEG_REMAP_0           0xA0u
#define SSD1306_CMD_SEG_REMAP_1           0xA1u
#define SSD1306_CMD_COM_SCAN_INC          0xC0u
#define SSD1306_CMD_COM_SCAN_DEC          0xC8u

#define SSD1306_CMD_SET_MULTIPLEX         0xA8u /* + ratio (0x0F..0x3F) */
#define SSD1306_CMD_SET_DISPLAY_OFFSET    0xD3u /* + offset (0..63) */
#define SSD1306_CMD_SET_DISPLAY_CLOCK_DIV 0xD5u /* + D[7:4]=osc, D[3:0]=divide */
#define SSD1306_CMD_SET_PRECHARGE         0xD9u /* + precharge period */
#define SSD1306_CMD_SET_COM_PINS          0xDAu /* + config */
#define SSD1306_CMD_SET_VCOMH_DESELECT    0xDBu /* + level */

#define SSD1306_CMD_CHARGE_PUMP           0x8Du
#define SSD1306_CHARGE_PUMP_DISABLE       0x10u
#define SSD1306_CHARGE_PUMP_ENABLE        0x14u

/* Scrolling (optional) */
#define SSD1306_CMD_DEACTIVATE_SCROLL     0x2Eu
#define SSD1306_CMD_ACTIVATE_SCROLL       0x2Fu
#define SSD1306_PAGES                     (SSD1306_HEIGHT / 8u)
#define SSD1306_CTRL_CMD                  0x00u
#define SSD1306_CTRL_DATA                 0x40u
/* Private enumerate/structure ---------------------------------------- */
/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
extern I2C_HandleTypeDef hi2c1;
ssd1306_t                ssd1306;
/* Private variables -------------------------------------------------- */
static volatile uint8_t b_oled_busy     = 0u; /* 1: frame transfer in progress */
static volatile uint8_t b_frame_pending = 0u; /* 1: one more frame queued */
static uint8_t          b_cur_page      = 0u;

/* Front buffer (draw here) */
uint8_t ssd1306_buffer[SSD1306_BUFFER_SIZE];

/* Snapshot buffer for DMA */
static uint8_t tx_buffer[SSD1306_BUFFER_SIZE];

/* Private function prototypes ---------------------------------------- */
static void ssd1306_kick_page(uint8_t page);
/* Function definitions ----------------------------------------------- */

void ssd1306_reset(void)
{
  /* for I2C - do nothing */
}

void ssd1306_write_command(uint8_t byte)
{
  (void) HAL_I2C_Mem_Write(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, SSD1306_CTRL_CMD, 1, &byte, 1, HAL_MAX_DELAY);
}

void ssd1306_write_data(uint8_t *buffer, size_t buff_size)
{
  (void) HAL_I2C_Mem_Write(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, SSD1306_CTRL_DATA, 1, buffer, buff_size,
                           HAL_MAX_DELAY);
}

/* Fills the Screenbuffer with values from a given buffer of a fixed length */
ssd1306_error_t ssd1306_fill_buffer(uint8_t *buf, uint32_t len)
{
  ssd1306_error_t ret = SSD1306_ERR;
  if (len <= SSD1306_BUFFER_SIZE)
  {
    memcpy(ssd1306_buffer, buf, len);
    ret = SSD1306_OK;
  }
  return ret;
}

/* Initialize the oled screen */
void ssd1306_init(void)
{
  /* Power-up guard */
  ssd1306_set_display_on(0u); /* = SSD1306_CMD_DISPLAY_OFF */

  /* Addressing mode: PAGE to work with per-page DMA */
  ssd1306_write_command(SSD1306_CMD_SET_MEMORY_MODE);
  ssd1306_write_command(SSD1306_MEMMODE_PAGE);

  /* Start line = 0 */
  ssd1306_write_command(SSD1306_CMD_SET_START_LINE | 0u);

  /* Segment remap (horizontal mirror) */
#ifdef SSD1306_MIRROR_HORIZ
  ssd1306_write_command(SSD1306_CMD_SEG_REMAP_0);
#else
  ssd1306_write_command(SSD1306_CMD_SEG_REMAP_1);
#endif

  /* COM scan direction (vertical mirror) */
#ifdef SSD1306_MIRROR_VERT
  ssd1306_write_command(SSD1306_CMD_COM_SCAN_INC);
#else
  ssd1306_write_command(SSD1306_CMD_COM_SCAN_DEC);
#endif

  /* Multiplex ratio by panel height */
  ssd1306_write_command(SSD1306_CMD_SET_MULTIPLEX);
#if (SSD1306_HEIGHT == 32)
  ssd1306_write_command(0x1Fu);
#elif (SSD1306_HEIGHT == 64)
  ssd1306_write_command(0x3Fu);
#elif (SSD1306_HEIGHT == 128)
  ssd1306_write_command(0x3Fu); /* common 128-line panels still use 0x3F effective */
#else
#error "Unsupported SSD1306_HEIGHT. Use 32/64/128."
#endif

  /* Display offset = 0 */
  ssd1306_write_command(SSD1306_CMD_SET_DISPLAY_OFFSET);
  ssd1306_write_command(0x00u);

  /* Display clock divide/oscillator */
  ssd1306_write_command(SSD1306_CMD_SET_DISPLAY_CLOCK_DIV);
  ssd1306_write_command(0x80u); /* default: osc=8, divide=0 */

  /* Pre-charge period */
  ssd1306_write_command(SSD1306_CMD_SET_PRECHARGE);
  ssd1306_write_command(0xF1u); /* common reliable value */

  /* COM pins hardware configuration */
  ssd1306_write_command(SSD1306_CMD_SET_COM_PINS);
#if (SSD1306_HEIGHT == 32)
  ssd1306_write_command(0x02u);
#else
  ssd1306_write_command(0x12u);
#endif

  /* VCOMH deselect level */
  ssd1306_write_command(SSD1306_CMD_SET_VCOMH_DESELECT);
  ssd1306_write_command(0x40u); /* ~0.77*Vcc */

  /* Contrast */
  ssd1306_write_command(SSD1306_CMD_SET_CONTRAST);
  ssd1306_write_command(0x7Fu);

  /* Entire display follows RAM, normal/inverse */
  ssd1306_write_command(SSD1306_CMD_ENTIRE_DISPLAY_RESUME);
#ifdef SSD1306_INVERSE_COLOR
  ssd1306_write_command(SSD1306_CMD_INVERT_DISPLAY);
#else
  ssd1306_write_command(SSD1306_CMD_NORMAL_DISPLAY);
#endif

  /* Charge pump */
  ssd1306_write_command(SSD1306_CMD_CHARGE_PUMP);
  ssd1306_write_command(SSD1306_CHARGE_PUMP_ENABLE);

  /* Column start (low/high) for page mode; respect X offset macros if defined */
#ifdef SSD1306_X_OFFSET_LOWER
  ssd1306_write_command((uint8_t) (SSD1306_CMD_SET_LOW_COLUMN | SSD1306_X_OFFSET_LOWER));
  ssd1306_write_command((uint8_t) (SSD1306_CMD_SET_HIGH_COLUMN | SSD1306_X_OFFSET_UPPER));
#else
  ssd1306_write_command(SSD1306_CMD_SET_LOW_COLUMN | 0x00u);
  ssd1306_write_command(SSD1306_CMD_SET_HIGH_COLUMN | 0x00u);
#endif

  /* Deactivate any scroll, then turn display on */
  ssd1306_write_command(SSD1306_CMD_DEACTIVATE_SCROLL);
  ssd1306_set_display_on(1u); /* = SSD1306_CMD_DISPLAY_ON */

  /* Clear both buffers and push first frame */
  memset(ssd1306_buffer, 0x00, sizeof(ssd1306_buffer));
  memset(tx_buffer, 0x00, sizeof(tx_buffer));
  ssd1306_update_screen();

  /* Mark initialized state if your struct tracks it */
  ssd1306.CurrentX    = 0u;
  ssd1306.CurrentY    = 0u;
  ssd1306.Initialized = 1u;
}
void ssd1306_fill(ssd1306_color_t color)
{
  memset(ssd1306_buffer, (color == Black) ? 0x00 : 0xFF, sizeof(ssd1306_buffer));
}

void ssd1306_update_screen(void)
{
  /* Queue if a frame is already in flight */
  if (b_oled_busy)
  {
    b_frame_pending = 1u;
    return;
  }

  /* Snapshot draw buffer for a stable DMA source */
  memcpy(tx_buffer, ssd1306_buffer, sizeof(tx_buffer));

  b_cur_page  = 0u;
  b_oled_busy = 1u;
  ssd1306_kick_page(b_cur_page);
}

uint8_t ssd1306_is_busy(void)
{
  return b_oled_busy;
}

void ssd1306_set_contrast(const uint8_t value)
{
  ssd1306_write_command(0x81);
  ssd1306_write_command(value);
}

void ssd1306_set_display_on(const uint8_t on)
{
  ssd1306.DisplayOn = (on != 0u);
  ssd1306_write_command(on ? 0xAF : 0xAE);
}

uint8_t ssd1306_get_display_on(void)
{
  return ssd1306.DisplayOn;
}

/* callbacks function ------------------------------------------------------ */
void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
  if (hi2c != &SSD1306_I2C_PORT || !b_oled_busy)
    return;

  b_cur_page++;
  if (b_cur_page >= SSD1306_PAGES)
  {
    /* Frame done */
    if (b_frame_pending)
    {
      b_frame_pending = 0u;
      memcpy(tx_buffer, ssd1306_buffer, sizeof(tx_buffer));
      b_cur_page = 0u;
      ssd1306_kick_page(b_cur_page);
    }
    else
    {
      b_oled_busy = 0u;
    }
    return;
  }

  ssd1306_kick_page(b_cur_page);
}

/* Private functions -------------------------------------------------- */
static void ssd1306_kick_page(uint8_t page)
{
  /* Set page and X offset */
  ssd1306_write_command((uint8_t) (0xB0u + page));
  ssd1306_write_command((uint8_t) (0x00u + SSD1306_X_OFFSET_LOWER));
  ssd1306_write_command((uint8_t) (0x10u + SSD1306_X_OFFSET_UPPER));

  /* Stream page data using DMA from the snapshot buffer */
  (void) HAL_I2C_Mem_Write_DMA(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, SSD1306_CTRL_DATA, 1,
                               &tx_buffer[(uint16_t) SSD1306_WIDTH * page], SSD1306_WIDTH);
}

/* End of file -------------------------------------------------------- */

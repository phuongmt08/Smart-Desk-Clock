/**
 * @file       bsp_flash.c
 * @version    3.0.0
 * @date       2025-08-18
 * @author     Phuong Mai
 * @brief      Dual-sector Flash (Config + Sensor) for STM32F4
 */
/* Includes ----------------------------------------------------------- */
#include "bsp_flash.h"

#include "stm32f4xx_hal.h"

#include <string.h>
/* Private defines ---------------------------------------------------- */
#define FLASH_ERASED_VALUE           0xFFFFFFFFu  // Flash erased state value (all bits set)

/* Layout inside a sector:
 * [header 16B][config region 4KB][sensor region (rest of sector)]
 */
#define HDR_SIZE                     ((uint32_t) sizeof(bsp_flash_sector_header_t))
#define CONFIG_START                 (HDR_SIZE)
#define CONFIG_END                   (HDR_SIZE + BSP_FLASH_CFG_SIZE)
#define SENSOR_START                 (HDR_SIZE + BSP_FLASH_CFG_SIZE)

/* Sensor record on flash: [payload 12B][commit 4B] = 16B */
#define SNS_PAYLOAD_BYTES            (BSP_FLASH_SENSOR_SIZE)  /* 12 */
#define SNS_RECORD_BYTES             (SNS_PAYLOAD_BYTES + 4u) /* 16 */

/* ----- Config record layout: [LEN(4B)][PAYLOAD(LEN bytes)][COMMIT(4B)] ---- */
#define CFG_REC_LEN_BYTES            4u
#define CFG_REC_COMMIT_BYTES         4u
#define CFG_REC_OVERHEAD             (CFG_REC_LEN_BYTES + CFG_REC_COMMIT_BYTES)
#define CFG_REC_TOTAL(len)           (CFG_REC_LEN_BYTES + (len) + CFG_REC_COMMIT_BYTES)

/* Calculate payload offset within config record */
#define CFG_REC_PAYLOAD_OFF(pos)     ((pos) + CFG_REC_LEN_BYTES)

/* Calculate commit marker offset within config record */
#define CFG_REC_COMMIT_OFF(pos, len) ((pos) + CFG_REC_LEN_BYTES + (len))

/* Private enumerate/structure ---------------------------------------- */
/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
/* Private variables -------------------------------------------------- */
/* Private function prototypes ---------------------------------------- */

/** @brief Convert flash address to STM32F4 sector number */
static int addr_to_sector(uint32_t base_addr);

/** @brief Erase flash sector by base address */
static bsp_flash_status_t flash_erase_sector(uint32_t base);

/** @brief Write 32-bit word to flash (assumes flash unlocked) */
static int flash_write_word(uint32_t addr, uint32_t w);

/** @brief Write data block to flash (4-byte aligned) */
static bsp_flash_status_t flash_write_block(uint32_t addr, const void *data, uint32_t size);

/** @brief Pack sensor struct into 3x uint32_t for flash storage */
static void sensor_pack(const bsp_flash_data_sensor_t *s, uint32_t out[3]);

/** @brief Unpack 3x uint32_t from flash into sensor struct */
static void sensor_unpack(const uint32_t in[3], bsp_flash_data_sensor_t *s);

/** @brief Find next write position in config region */
static uint32_t cfg_scan_tail(const bsp_flash_region_t *r);

/** @brief Find next write position in sensor data region */
static uint32_t data_scan_tail(const bsp_flash_region_t *r);

/** @brief Find last valid config record offset and length */
static void cfg_find_last(const bsp_flash_region_t *r, uint32_t *off_payload, uint32_t *len_bytes);

/** @brief Get pointer to sector header */
static bsp_flash_sector_header_t *sector_hdr(const bsp_flash_region_t *r);

/** @brief Write sector header safely (SOF marker last) */
static bsp_flash_status_t write_header(uint32_t base, const bsp_flash_sector_header_t *hdr);

/** @brief Swap active sector when current is full */
static bsp_flash_status_t swap_sector(bsp_flash_dual_t *dr);
/* Function definitions ----------------------------------------------- */
bsp_flash_status_t
bsp_flash_dual_init(bsp_flash_dual_t *dr, uint32_t base0, uint32_t size0, uint32_t base1, uint32_t size1)
{
  if (!dr)
    return BSP_FLASH_ERR_NULL_PTR;

  /* Validate sector base và kích thước (inline, không tạo hàm phụ) */
  if (addr_to_sector(base0) < 0 || addr_to_sector(base1) < 0)
    return BSP_FLASH_ERR_INVALID_ARG;

  /* size phải >= header + config 4KB + ít nhất 1 sensor record (12B + 4B commit) và chia hết 4 */
  if (((size0 & 3u) != 0u) || ((size1 & 3u) != 0u))
    return BSP_FLASH_ERR_INVALID_ARG;

  if (size0 < (sizeof(bsp_flash_sector_header_t) + BSP_FLASH_CFG_SIZE + (BSP_FLASH_SENSOR_SIZE + 4u)))
    return BSP_FLASH_ERR_INVALID_ARG;

  if (size1 < (sizeof(bsp_flash_sector_header_t) + BSP_FLASH_CFG_SIZE + (BSP_FLASH_SENSOR_SIZE + 4u)))
    return BSP_FLASH_ERR_INVALID_ARG;

  dr->sectors[0].base   = base0;
  dr->sectors[0].size   = size0;
  dr->sectors[0].inited = 1u;
  dr->sectors[1].base   = base1;
  dr->sectors[1].size   = size1;
  dr->sectors[1].inited = 1u;

  bsp_flash_sector_header_t *h0 = (bsp_flash_sector_header_t *) dr->sectors[0].base;
  bsp_flash_sector_header_t *h1 = (bsp_flash_sector_header_t *) dr->sectors[1].base;

  if ((h0->sof == BSP_FLASH_SOF_MARKER) && (h1->sof == BSP_FLASH_SOF_MARKER))
  {
    /* So sánh gen an toàn overflow: a mới hơn b nếu (a-b) < 2^31 */
    dr->active = ((uint32_t) (h0->gen - h1->gen) < 0x80000000u) ? 0u : 1u;
  }
  else if (h0->sof == BSP_FLASH_SOF_MARKER)
  {
    dr->active = 0u;
  }
  else if (h1->sof == BSP_FLASH_SOF_MARKER)
  {
    dr->active = 1u;
  }
  else
  {
    /* Chưa init: erase sector 0 và viết header ban đầu */
    if (flash_erase_sector(base0) != BSP_FLASH_OK)
      return BSP_FLASH_ERR_ERASE;
    bsp_flash_sector_header_t init = {
      BSP_FLASH_SOF_MARKER, 0u, (uint32_t) sizeof(bsp_flash_sector_header_t), /* cfg_ptr init */
      (uint32_t) (sizeof(bsp_flash_sector_header_t) + BSP_FLASH_CFG_SIZE)     /* data_ptr init */
    };
    if (write_header(base0, &init) != BSP_FLASH_OK)
      return BSP_FLASH_ERR_PROGRAM;
    dr->active = 0u;
  }

  return BSP_FLASH_OK;
}
bsp_flash_status_t bsp_flash_write_config(bsp_flash_dual_t *dr, const void *cfg, uint32_t size)
{
  if (!dr || !cfg || size == 0u)
    return BSP_FLASH_ERR_NULL_PTR;
  if ((size & 3u) != 0u)
    return BSP_FLASH_ERR_INVALID_ARG;
  if ((size + 8u) > BSP_FLASH_CFG_SIZE) /* LEN(4) + PAYLOAD(size) + COMMIT(4) */
    return BSP_FLASH_ERR_NO_SPACE;

  bsp_flash_region_t *r = &dr->sectors[dr->active];

  uint32_t tail       = cfg_scan_tail(r);
  uint32_t space_need = CFG_REC_TOTAL(size);

  if (tail + space_need > CONFIG_END)
  {
    if (swap_sector(dr) != BSP_FLASH_OK)
      return BSP_FLASH_ERR_ERASE;
    r    = &dr->sectors[dr->active];
    tail = cfg_scan_tail(r);
  }

  HAL_FLASH_Unlock();
  /* LEN */
  if (flash_write_word(r->base + tail, size) != 0)
  {
    HAL_FLASH_Lock();
    return BSP_FLASH_ERR_PROGRAM;
  }
  /* PAYLOAD */
  if (flash_write_block(r->base + CFG_REC_PAYLOAD_OFF(tail), cfg, size) != BSP_FLASH_OK)
  {
    HAL_FLASH_Lock();
    return BSP_FLASH_ERR_PROGRAM;
  }
  /* COMMIT */
  if (flash_write_word(r->base + CFG_REC_COMMIT_OFF(tail, size), BSP_FLASH_CFG_COMMIT) != 0)
  {
    HAL_FLASH_Lock();
    return BSP_FLASH_ERR_PROGRAM;
  }
  HAL_FLASH_Lock();

  return BSP_FLASH_OK;
}

uint32_t bsp_flash_read_config(const bsp_flash_dual_t *dr, void *out, uint32_t max_size)
{
  if (!dr || !out || max_size == 0u)
    return 0u;

  const bsp_flash_region_t *r = &dr->sectors[dr->active];

  uint32_t off = 0u, len = 0u;
  cfg_find_last(r, &off, &len);
  if (len == 0u)
    return 0u;

  uint32_t n = (len > max_size) ? max_size : len;
  memcpy(out, (const void *) (r->base + off), n);
  return n;
}

bsp_flash_status_t bsp_flash_write_sensor(bsp_flash_dual_t *dr, const bsp_flash_data_sensor_t *s)
{
  if (!dr || !s)
    return BSP_FLASH_ERR_NULL_PTR;

  bsp_flash_region_t *r = &dr->sectors[dr->active];

  uint32_t tail = data_scan_tail(r);
  if (tail + SNS_RECORD_BYTES > r->size)
  {
    if (swap_sector(dr) != BSP_FLASH_OK)
      return BSP_FLASH_ERR_ERASE;
    r    = &dr->sectors[dr->active];
    tail = data_scan_tail(r);
  }

  uint32_t w[3];
  sensor_pack(s, w);

  HAL_FLASH_Unlock();
  for (int i = 0; i < 3; i++)
  {
    if (flash_write_word(r->base + tail + (uint32_t) i * 4u, w[i]) != 0)
    {
      HAL_FLASH_Lock();
      return BSP_FLASH_ERR_PROGRAM;
    }
  }
  if (flash_write_word(r->base + tail + SNS_PAYLOAD_BYTES, BSP_FLASH_SNS_COMMIT) != 0)
  {
    HAL_FLASH_Lock();
    return BSP_FLASH_ERR_PROGRAM;
  }
  HAL_FLASH_Lock();

  return BSP_FLASH_OK;
}

uint32_t bsp_flash_read_sensor_recent(const bsp_flash_dual_t  *dr,
                                      uint32_t                 now_ts,
                                      uint32_t                 duration_sec,
                                      bsp_flash_data_sensor_t *out,
                                      uint32_t                 max_entries)
{
  if (!dr || !out || max_entries == 0u)
    return 0u;

  const bsp_flash_region_t *r = &dr->sectors[dr->active];

  uint32_t addr = r->base + SENSOR_START;
  uint32_t end  = r->base + data_scan_tail(r);
  uint32_t cnt  = 0u;

  while (addr + SNS_RECORD_BYTES <= end && cnt < max_entries)
  {
    uint32_t commit = *(const uint32_t *) (addr + SNS_PAYLOAD_BYTES);
    if (commit != BSP_FLASH_SNS_COMMIT)
      break;

    bsp_flash_data_sensor_t tmp;
    sensor_unpack((const uint32_t *) addr, &tmp);
    if (tmp.timestamp >= (now_ts - duration_sec))
    {
      out[cnt++] = tmp;
    }
    addr += SNS_RECORD_BYTES;
  }
  return cnt;
}

/* Private definitions ----------------------------------------------- */

static int addr_to_sector(uint32_t base_addr)
{
  switch (base_addr)
  {
  case 0x08000000u: return FLASH_SECTOR_0;
  case 0x08004000u: return FLASH_SECTOR_1;
  case 0x08008000u: return FLASH_SECTOR_2;
  case 0x0800C000u: return FLASH_SECTOR_3;
  case 0x08010000u: return FLASH_SECTOR_4;
  case 0x08020000u: return FLASH_SECTOR_5;
  case 0x08040000u: return FLASH_SECTOR_6;
  case 0x08060000u: return FLASH_SECTOR_7;
  default: return -1;
  }
}

static bsp_flash_status_t flash_erase_sector(uint32_t base)
{
  int sector = addr_to_sector(base);
  if (sector < 0)
    return BSP_FLASH_ERR_INVALID_ARG;

  FLASH_EraseInitTypeDef erase        = { 0 };
  uint32_t               sector_error = 0;

  HAL_FLASH_Unlock();
  erase.TypeErase    = FLASH_TYPEERASE_SECTORS;
  erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
  erase.Sector       = (uint32_t) sector;
  erase.NbSectors    = 1;
  if (HAL_FLASHEx_Erase(&erase, &sector_error) != HAL_OK)
  {
    HAL_FLASH_Lock();
    return BSP_FLASH_ERR_ERASE;
  }
  HAL_FLASH_Lock();
  return BSP_FLASH_OK;
}

static int flash_write_word(uint32_t addr, uint32_t w)
{
  if ((addr & 3u) != 0u)
    return -1;
  return (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr, w) == HAL_OK) ? 0 : -1;
}

static bsp_flash_status_t flash_write_block(uint32_t addr, const void *data, uint32_t size)
{
  if ((size & 3u) != 0u)
    return BSP_FLASH_ERR_INVALID_ARG; /* require 4-byte multiple */
  if ((addr & 3u) != 0u)
    return BSP_FLASH_ERR_INVALID_ARG;

  const uint32_t *p     = (const uint32_t *) data;
  uint32_t        words = size / 4u;
  for (uint32_t i = 0; i < words; i++)
  {
    if (flash_write_word(addr + i * 4u, p[i]) != 0)
      return BSP_FLASH_ERR_PROGRAM;
  }
  return BSP_FLASH_OK;
}

static void sensor_pack(const bsp_flash_data_sensor_t *s, uint32_t out[3])
{
  out[0] = s->timestamp;
  out[1] = ((uint32_t) s->pm25 << 16) | (uint32_t) s->aqi;
  out[2] = ((uint32_t) (uint16_t) s->humidity << 16) | ((uint32_t) (uint16_t) s->temperature);
}

static void sensor_unpack(const uint32_t in[3], bsp_flash_data_sensor_t *s)
{
  s->timestamp   = in[0];
  s->aqi         = (uint16_t) (in[1] & 0xFFFFu);
  s->pm25        = (uint16_t) (in[1] >> 16);
  s->temperature = (int16_t) (in[2] & 0xFFFFu);
  s->humidity    = (int16_t) (in[2] >> 16);
}

static bsp_flash_sector_header_t *sector_hdr(const bsp_flash_region_t *r)
{
  return (bsp_flash_sector_header_t *) r->base;
}

/* Write header safely:
 *  - program gen/cfg_ptr/data_ptr first
 *  - program sof (marker) LAST to activate the sector
 */
static bsp_flash_status_t write_header(uint32_t base, const bsp_flash_sector_header_t *hdr)
{
  HAL_FLASH_Unlock();
  if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base + 4u, hdr->gen) != HAL_OK
      || HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base + 8u, hdr->cfg_ptr) != HAL_OK
      || HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base + 12u, hdr->data_ptr) != HAL_OK
      || HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base + 0u, hdr->sof) != HAL_OK)
  {
    HAL_FLASH_Lock();
    return BSP_FLASH_ERR_PROGRAM;
  }
  HAL_FLASH_Lock();
  return BSP_FLASH_OK;
}

static uint32_t cfg_scan_tail(const bsp_flash_region_t *r)
{
  uint32_t pos = CONFIG_START;
  while (pos + 8u <= CONFIG_END)
  {
    uint32_t len = *(const uint32_t *) (r->base + pos);
    if (len == 0xFFFFFFFFu || len == 0u)
      break;
    if ((len & 3u) != 0u)
      break; /* bảo vệ: len phải bội số 4 */
    uint32_t step = 4u + len + 4u;
    if (pos + step > CONFIG_END)
      break;
    uint32_t commit = *(const uint32_t *) (r->base + pos + 4u + len);
    if (commit != BSP_FLASH_CFG_COMMIT)
      break;
    pos += step;
  }
  return pos;
}
static void cfg_find_last(const bsp_flash_region_t *r, uint32_t *off_payload, uint32_t *len_bytes)
{
  uint32_t pos = CONFIG_START, last_payload = 0u, last_len = 0u;
  while (pos + 8u <= CONFIG_END)
  {
    uint32_t len = *(const uint32_t *) (r->base + pos);
    if (len == 0xFFFFFFFFu || len == 0u)
      break;
    if ((len & 3u) != 0u)
      break;
    uint32_t step = 4u + len + 4u;
    if (pos + step > CONFIG_END)
      break;
    uint32_t commit = *(const uint32_t *) (r->base + pos + 4u + len);
    if (commit != BSP_FLASH_CFG_COMMIT)
      break;
    last_payload = pos + 4u;
    last_len     = len;
    pos += step;
  }
  if (off_payload)
    *off_payload = last_payload;
  if (len_bytes)
    *len_bytes = last_len;
}
static uint32_t data_scan_tail(const bsp_flash_region_t *r)
{
  uint32_t pos = SENSOR_START;
  while (pos + SNS_RECORD_BYTES <= r->size)
  {
    uint32_t commit = *(const uint32_t *) (r->base + pos + SNS_PAYLOAD_BYTES);
    if (commit != BSP_FLASH_SNS_COMMIT)
      break;
    pos += SNS_RECORD_BYTES;
  }
  return pos;
}
static bsp_flash_status_t swap_sector(bsp_flash_dual_t *dr)
{
  uint8_t                   new_idx = 1u - dr->active;
  const bsp_flash_region_t *old     = &dr->sectors[dr->active];
  bsp_flash_region_t       *nr      = &dr->sectors[new_idx];

  if (flash_erase_sector(nr->base) != BSP_FLASH_OK)
    return BSP_FLASH_ERR_ERASE;

  uint32_t new_cfg_ptr  = CONFIG_START;
  uint32_t new_data_ptr = SENSOR_START;

  /* Copy last config (optional) */
  uint32_t off, len;
  cfg_find_last(old, &off, &len);
  if (len > 0u && (new_cfg_ptr + CFG_REC_TOTAL(len) <= CONFIG_END))
  {
    HAL_FLASH_Unlock();
    if (flash_write_word(nr->base + new_cfg_ptr, len) != 0)
    {
      HAL_FLASH_Lock();
      return BSP_FLASH_ERR_PROGRAM;
    }
    if (flash_write_block(nr->base + CFG_REC_PAYLOAD_OFF(new_cfg_ptr), (const void *) (old->base + off), len)
        != BSP_FLASH_OK)
    {
      HAL_FLASH_Lock();
      return BSP_FLASH_ERR_PROGRAM;
    }
    if (flash_write_word(nr->base + CFG_REC_COMMIT_OFF(new_cfg_ptr, len), BSP_FLASH_CFG_COMMIT) != 0)
    {
      HAL_FLASH_Lock();
      return BSP_FLASH_ERR_PROGRAM;
    }
    HAL_FLASH_Lock();
    new_cfg_ptr += CFG_REC_TOTAL(len);
  }

  /* Write header safely (sof last) */
  bsp_flash_sector_header_t hdr = { BSP_FLASH_SOF_MARKER, sector_hdr(old)->gen + 1u, new_cfg_ptr,
                                    new_data_ptr };
  if (write_header(nr->base, &hdr) != BSP_FLASH_OK)
    return BSP_FLASH_ERR_PROGRAM;

  dr->active = new_idx;
  return BSP_FLASH_OK;
}
/* End of file -------------------------------------------------------- */

/**
 * @file       bsp_flash.h
 * @version    3.0.0
 * @date       2025-08-18
 * @author     Phuong Mai
 * @brief      Dual-sector Flash (Config + Sensor) for STM32F4
 */

#ifndef __BSP_FLASH_H
#define __BSP_FLASH_H
/* Includes ----------------------------------------------------------- */
#include <stdint.h>

/* Public defines ----------------------------------------------------- */
#define BSP_FLASH_SOF_MARKER   0xDEADBEEFu /* sector valid marker */

#define BSP_FLASH_CFG_SIZE     (4u * 1024u) /* 4 KB config region per sector */

#define BSP_FLASH_SENSOR_WORDS 3u
#define BSP_FLASH_SENSOR_SIZE  (BSP_FLASH_SENSOR_WORDS * 4u) /* payload: 12B */

/* Per-entry commit markers (power-loss safe) */
#define BSP_FLASH_CFG_COMMIT   0xCC33AA55u /* config record committed */
#define BSP_FLASH_SNS_COMMIT   0x5A5A5A5Au /* sensor record committed */
/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Flash operation status codes
 * @note  Used by all flash functions to indicate success or failure type
 */
typedef enum
{
  BSP_FLASH_OK = 0,         /**< Operation completed successfully */
  BSP_FLASH_ERR_NULL_PTR,   /**< Null pointer passed as parameter */
  BSP_FLASH_ERR_ERASE,      /**< Flash sector erase failed */
  BSP_FLASH_ERR_PROGRAM,    /**< Flash programming/write failed */
  BSP_FLASH_ERR_NO_SPACE,   /**< Insufficient flash space available */
  BSP_FLASH_ERR_INVALID_ARG /**< Invalid argument (alignment, size, etc.) */
} bsp_flash_status_t;
/**
 * @brief Sensor data structure stored in flash
 * @note  Total size: 12 bytes payload + 4 bytes commit marker = 16 bytes per record
 *        Packed efficiently for flash storage with sensor_pack/unpack functions
 */
typedef struct
{
  uint32_t timestamp;   /**< Unix timestamp when data was recorded */
  uint16_t aqi;         /**< Air Quality Index (0-500 range typically) */
  uint16_t pm25;        /**< PM2.5 concentration in μg/m³ */
  int16_t  temperature; /**< Temperature in 0.1°C units (e.g., 235 = 23.5°C) */
  int16_t  humidity;    /**< Humidity in 0.1% units (e.g., 456 = 45.6%) */
} bsp_flash_data_sensor_t;

/**
 * @brief Sector header stored at beginning of each flash sector
 * @note  Written only during sector initialization and swap operations
 *        Layout: [sof][gen][cfg_ptr][data_ptr] = 16 bytes total
 *        SOF marker written last to atomically activate sector
 */
typedef struct
{
  uint32_t sof;      /**< Start-of-Flash marker (BSP_FLASH_SOF_MARKER when valid) */
  uint32_t gen;      /**< Generation counter, increments on each sector swap */
  uint32_t cfg_ptr;  /**< Initial config write offset (set during swap, not updated) */
  uint32_t data_ptr; /**< Initial data write offset (set during swap, not updated) */
} bsp_flash_sector_header_t;

/**
 * @brief Single flash sector/region descriptor
 * @note  Represents one physical flash sector with base address and size
 */
typedef struct
{
  uint32_t base;   /**< Flash sector base address (must be sector-aligned) */
  uint32_t size;   /**< Flash sector size in bytes */
  uint8_t  inited; /**< Initialization flag (1 = initialized, 0 = not initialized) */
} bsp_flash_region_t;

/**
 * @brief Dual-sector flash management structure
 * @note  Implements wear leveling and power-loss safety using two sectors
 *        Active sector determined by generation counter in headers
 *        Layout per sector: [header 16B][config 4KB][sensor data (remaining)]
 */
typedef struct
{
  bsp_flash_region_t sectors[2]; /**< Two flash sectors for redundancy */
  uint8_t            active;     /**< Active sector index (0 or 1) */
} bsp_flash_dual_t;
/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */
/* Public function prototypes ----------------------------------------- */

/**
 * @brief Initialize dual-sector flash system
 * @param[out] dr Dual-sector descriptor to initialize
 * @param[in] base0 Base address of sector 0
 * @param[in] size0 Size of sector 0 in bytes
 * @param[in] base1 Base address of sector 1
 * @param[in] size1 Size of sector 1 in bytes
 * @return BSP_FLASH_OK on success, error code otherwise
 * @note Determines active sector by checking headers and generation counters
 *       If no valid sectors found, initializes sector 0 as default
 */
bsp_flash_status_t
bsp_flash_dual_init(bsp_flash_dual_t *dr, uint32_t base0, uint32_t size0, uint32_t base1, uint32_t size1);

/**
 * @brief Write configuration data to active sector
 * @param[in,out] dr Dual-sector descriptor
 * @param[in] cfg Configuration data buffer
 * @param[in] size Size of config data (must be 4-byte aligned)
 * @return BSP_FLASH_OK on success, error code otherwise
 * @note Format: [LEN(4B)][PAYLOAD(size)][COMMIT(4B)]
 *       Triggers sector swap if insufficient space in current sector
 *       Only most recent config is preserved during swap
 */
bsp_flash_status_t bsp_flash_write_config(bsp_flash_dual_t *dr, const void *cfg, uint32_t size);

/**
 * @brief Write sensor data record to active sector
 * @param[in,out] dr Dual-sector descriptor
 * @param[in] s Sensor data to write
 * @return BSP_FLASH_OK on success, error code otherwise
 * @note Format: [PAYLOAD(12B)][COMMIT(4B)] = 16 bytes total
 *       Triggers sector swap if insufficient space in current sector
 *       All sensor data is lost during swap (config preserved)
 */
bsp_flash_status_t bsp_flash_write_sensor(bsp_flash_dual_t *dr, const bsp_flash_data_sensor_t *s);

/**
 * @brief Read most recent configuration from active sector
 * @param[in] dr Dual-sector descriptor
 * @param[out] out Buffer to store config data
 * @param[in] max_size Maximum bytes to read
 * @return Number of bytes actually read, 0 if no config found
 * @note Returns the last successfully committed config record
 *       Caller must ensure output buffer is large enough
 */
uint32_t bsp_flash_read_config(const bsp_flash_dual_t *dr, void *out, uint32_t max_size);

/**
 * @brief Read sensor records within specified time window
 * @param[in] dr Dual-sector descriptor
 * @param[in] now_ts Current timestamp reference
 * @param[in] duration_sec Time window in seconds (backward from now_ts)
 * @param[out] out Array to store sensor records
 * @param[in] max_entries Maximum number of entries to read
 * @return Number of sensor records actually read
 * @note Reads records where timestamp >= (now_ts - duration_sec)
 *       Records are read in chronological order (oldest first)
 *       Stops at first uncommitted or invalid record
 */
uint32_t bsp_flash_read_sensor_recent(const bsp_flash_dual_t  *dr,
                                      uint32_t                 now_ts,
                                      uint32_t                 duration_sec,
                                      bsp_flash_data_sensor_t *out,
                                      uint32_t                 max_entries);

#endif /* __BSP_FLASH_H */

/**
 * @file       srv_user_config.h
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-19
 * @author     Chinh Nguyen
 *
 * @brief      User configuration service implementation
 *
 */

#ifndef INC_SRV_USER_CONFIG_H_
#define INC_SRV_USER_CONFIG_H_

/* Includes ----------------------------------------------------------- */
#include "bsp_flash.h"
#include "err.h"

#include <stdbool.h>
#include <stdint.h>
/* Public defines ----------------------------------------------------- */
#define SRV_USER_CONFIG_MAX_ALARMS          8u
#define SRV_USER_CONFIG_FLASH_SECTOR_6_ADDR 0x08040000u
#define SRV_USER_CONFIG_FLASH_SECTOR_7_ADDR 0x08060000u
#define SRV_USER_CONFIG_FLASH_SIZE          (128u * 1024u)

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Alarm tone types
 */
/* Tone */
enum
{
  ALARM_TONE_1 = 0,
  ALARM_TONE_2,
  ALARM_TONE_3
};
typedef uint8_t srv_user_config_alarm_tone_t;

/* Status */
enum
{
  ALARM_OFF = 0,
  ALARM_ON
};
typedef uint8_t srv_user_config_alarm_status_t;

/* Display mode */
enum
{
  DISPLAY_MODE_DARK = 0,
  DISPLAY_MODE_LIGHT
};
typedef uint8_t srv_user_config_display_mode_t;
/* clock mode */
enum
{
  CLOCK_MODE_DIGITAL = 0,
  CLOCK_MODE_ANALOG
};
typedef uint8_t srv_user_config_clock_mode_t;
/**
 * @brief Alarm settings structure (packed, no padding)
 */
typedef struct
{
  srv_user_config_alarm_status_t status;
  srv_user_config_alarm_tone_t   tones;
  uint8_t                        hours;
  uint8_t                        minutes;
} srv_user_config_alarm_t;

/**
 * @brief Sampling configuration
 */
typedef struct
{
  uint16_t sampling_time_ms;
  uint16_t sensitive_of_filter;
} srv_user_config_sampling_t;

/**
 * @brief Main user configuration structure
 *        Packed to fit into Flash words efficiently.
 */
typedef struct
{
  uint8_t                        alarm_count;
  uint8_t                        snooze_time;
  srv_user_config_clock_mode_t   clock_mode;
  srv_user_config_display_mode_t display_mode;
  srv_user_config_alarm_t        alarms[SRV_USER_CONFIG_MAX_ALARMS];  // Alarm settings array (0...7)
  srv_user_config_sampling_t     sampling;
} srv_user_config_t;

/**
 * @brief User configuration status codes
 */
typedef enum
{
  SRV_USER_CONFIG_OK = 0,
  SRV_USER_CONFIG_ERR_NULL_PTR,
  SRV_USER_CONFIG_ERR_INVALID_ARG,
  SRV_USER_CONFIG_ERR_FLASH_INIT,
  SRV_USER_CONFIG_ERR_FLASH_WRITE,
  SRV_USER_CONFIG_ERR_FLASH_ERASE,
  SRV_USER_CONFIG_ERR_CORRUPTED,
  SRV_USER_CONFIG_ERR_VERSION_MISMATCH
} srv_user_config_status_t;

/* Public function prototypes ----------------------------------------- */

/**
 * @brief Initialize user configuration system
 * @return Status code
 */
srv_user_config_status_t srv_user_config_init(srv_user_config_t *config);

/**
 * @brief Load configuration from Flash
 * @param config Pointer to configuration structure to fill
 * @return Status code
 */
srv_user_config_status_t srv_user_config_load(srv_user_config_t *config);

/**
 * @brief Save configuration to Flash
 * @param config Pointer to configuration structure to save
 * @return Status code
 */
srv_user_config_status_t srv_user_config_save(const srv_user_config_t *config);

/**
 * @brief Reset configuration to factory defaults
 * @param config Pointer to configuration structure to reset
 * @return Status code
 */
srv_user_config_status_t srv_user_config_reset_defaults(srv_user_config_t *config);

/**
 * @brief Get specific alarm settings
 * @param config Pointer to configuration
 * @param alarm_index Alarm index (0 to USER_CONFIG_MAX_ALARMS-1)  // 0..7
 * @param alarm Output alarm settings
 * @return Status code
 */
srv_user_config_status_t srv_user_config_get_alarms(const srv_user_config_t *config,
                                                    srv_user_config_alarm_t *alarms_out,
                                                    uint8_t                 *count_out);

/**
 * @brief Set specific alarm settings
 * @param config Pointer to configuration
 * @param alarm_index Alarm index (0 to USER_CONFIG_MAX_ALARMS-1)  // 0..7
 * @param alarm Input alarm settings
 * @return Status code
 */
srv_user_config_status_t
srv_user_config_set_alarms(srv_user_config_t *config, srv_user_config_alarm_t *alarms_in, uint8_t count_in);

/**
 * @brief Get sampling configuration
 * @param config Pointer to configuration
 * @param sampling Output sampling configuration
 * @return Status code
 */
srv_user_config_status_t srv_user_config_get_sampling(const srv_user_config_t    *config,
                                                      srv_user_config_sampling_t *sampling);

/**
 * @brief Set sampling configuration
 * @param config Pointer to configuration
 * @param sampling Input sampling configuration
 * @return Status code
 */
srv_user_config_status_t srv_user_config_set_sampling(srv_user_config_t                *config,
                                                      const srv_user_config_sampling_t *sampling);

/**
 * @brief Get display mode
 * @param config Pointer to configuration
 * @param mode Output display mode
 * @return Status code
 */
srv_user_config_status_t srv_user_config_get_display_mode(const srv_user_config_t        *config,
                                                          srv_user_config_display_mode_t *mode);

/**
 * @brief Set display mode
 * @param config Pointer to configuration
 * @param mode Input display mode
 * @return Status code
 */
srv_user_config_status_t srv_user_config_set_display_mode(srv_user_config_t             *config,
                                                          srv_user_config_display_mode_t mode);

#endif /* INC_SRV_USER_CONFIG_H_ */

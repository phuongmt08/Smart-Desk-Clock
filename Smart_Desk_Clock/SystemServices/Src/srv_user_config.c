/**
 * @file       srv_user_config.c
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-19
 * @author     Chinh Nguyen
 *
 * @brief      User configuration service implementation
 *
 */
/* Includes ----------------------------------------------------------- */
#include "srv_user_config.h"

#include <string.h>

/* Private variables -------------------------------------------------- */
static bsp_flash_dual_t g_flash_dual;  // Flash region descriptor where configuration is stored

/* Private function prototypes ---------------------------------------- */
/* Function definitions ----------------------------------------------- */

srv_user_config_status_t srv_user_config_init(srv_user_config_t *config)
{
  // Initialize flash region where user config will be stored
  bsp_flash_status_t flash_status =
    bsp_flash_dual_init(&g_flash_dual, SRV_USER_CONFIG_FLASH_SECTOR_6_ADDR, SRV_USER_CONFIG_FLASH_SIZE,
                        SRV_USER_CONFIG_FLASH_SECTOR_7_ADDR, SRV_USER_CONFIG_FLASH_SIZE);

  if (flash_status != BSP_FLASH_OK)
  {
    return SRV_USER_CONFIG_ERR_FLASH_INIT;
  }

  // Try to load config from Flash into RAM
  srv_user_config_status_t load_status = srv_user_config_load(config);
  if (load_status != SRV_USER_CONFIG_OK)
  {
    // Reset defaults if corrupted or invalid
    //    srv_user_config_reset_defaults(config);
    //    srv_user_config_save(config);
    return SRV_USER_CONFIG_ERR_CORRUPTED;
  }

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_load(srv_user_config_t *config)
{
  if (!config)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  // Read configuration structure from flash (active sector)
  uint32_t read = bsp_flash_read_config(&g_flash_dual, config, sizeof(srv_user_config_t));

  // Check if full structure was read
  if (read != sizeof(srv_user_config_t))
  {
    return SRV_USER_CONFIG_ERR_CORRUPTED;
  }

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_save(const srv_user_config_t *config)
{
  if (!config)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  // Write configuration structure to flash (alternate sector)
  bsp_flash_status_t flash_status = bsp_flash_write_config(&g_flash_dual, config, sizeof(srv_user_config_t));

  // Check write result
  if (flash_status != BSP_FLASH_OK)
  {
    return SRV_USER_CONFIG_ERR_FLASH_WRITE;
  }

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_reset_defaults(srv_user_config_t *config)
{
  if (!config)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  // Clear structure (set all fields to zero)
  //	memset(config, 0, sizeof(srv_user_config_t));

  // Default: no alarms
  //	config->alarm_count = 0;
  // Default alarms: all OFF, tone 1, at 07:00
  //	for (uint8_t i = 0; i < SRV_USER_CONFIG_MAX_ALARMS; i++)
  //	{
  //		config->alarms[i].status = ALARM_OFF; // Disabled
  //		config->alarms[i].tones = ALARM_TONE_1; // Default tone
  //		// Default time: 07:00
  //		config->alarms[i].hours = 0;
  //		config->alarms[i].minutes = 0;
  //	}

  config->clock_mode                   = 0;  // digital mode
  config->snooze_time                  = 2;  // 2 minutes
  config->sampling.sampling_time_ms    = 2000;
  config->sampling.sensitive_of_filter = 15;

  // Default display mode: 0(DARK)
  config->display_mode = DISPLAY_MODE_DARK;
  srv_user_config_save(config);

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_get_alarms(const srv_user_config_t *config,
                                                    srv_user_config_alarm_t *alarms_out,
                                                    uint8_t                 *count_out)
{
  if (!config || !alarms_out || !count_out)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  // Copy alarms data in config to user buffer
  memcpy(alarms_out, config->alarms, sizeof(config->alarms));

  // Return number of alarms
  *count_out = config->alarm_count;

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t
srv_user_config_set_alarms(srv_user_config_t *config, srv_user_config_alarm_t *alarms_in, uint8_t count_in)
{
  if (!config || !alarms_in)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  if (count_in > SRV_USER_CONFIG_MAX_ALARMS)
  {
    return SRV_USER_CONFIG_ERR_INVALID_ARG;
  }

  // Copy input alarms into config
  for (uint8_t i = 0; i < count_in; i++)
  {
    config->alarms[i] = alarms_in[i];
  }

  // Update alarm count
  config->alarm_count = count_in;

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_get_sampling(const srv_user_config_t    *config,
                                                      srv_user_config_sampling_t *sampling)
{
  if (!config || !sampling)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  // Copy sampling config from structure
  *sampling = config->sampling;

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_set_sampling(srv_user_config_t                *config,
                                                      const srv_user_config_sampling_t *sampling)
{
  if (!config || !sampling)
  {
    return SRV_USER_CONFIG_ERR_NULL_PTR;
  }

  // Update sampling configuration
  config->sampling = *sampling;

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_get_display_mode(const srv_user_config_t        *config,
                                                          srv_user_config_display_mode_t *mode)
{
  if (!config || !mode)
    return SRV_USER_CONFIG_ERR_NULL_PTR;

  // Return current display mode
  *mode = config->display_mode;

  return SRV_USER_CONFIG_OK;
}

srv_user_config_status_t srv_user_config_set_display_mode(srv_user_config_t             *config,
                                                          srv_user_config_display_mode_t mode)
{
  if (!config)
    return SRV_USER_CONFIG_ERR_NULL_PTR;

  // Validate enum value
  if (mode != DISPLAY_MODE_DARK && mode != DISPLAY_MODE_LIGHT)
    return SRV_USER_CONFIG_ERR_INVALID_ARG;

  // Update display mode
  config->display_mode = mode;

  return SRV_USER_CONFIG_OK;
}

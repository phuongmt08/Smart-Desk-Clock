/**
 * @file       bsp_notify.c
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-8-10
 * @author     Phuong Mai
 * @brief      BSP Notify: play tones or melodies via buzzer for system events.
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef __BSP_NOTIFY_H
#define __BSP_NOTIFY_H
/* Includes ----------------------------------------------------------- */

#include "buzzer.h"
#include "mw_melody.h"

#include <stdbool.h>
/* Public defines ----------------------------------------------------- */

/* Public enumerate/structure ----------------------------------------- */
typedef enum
{
  BSP_BUZZER_OK        = BUZZER_OK,       /**< Operation successful */
  BSP_BUZZER_ERR       = BUZZER_ERR,      /**< Generic error */
  BSP_BUZZER_ERR_PARAM = BUZZER_ERR_PARAM /**< Invalid parameter */
} bsp_buzzer_err_t;
/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */

/* Public function prototypes ----------------------------------------- */

/**
 * @brief Initialize buzzer notification driver
 *
 * @return
 *  - BUZZER_OK  : Initialization successful
 *  - BUZZER_ERR : Initialization failed
 */
bsp_buzzer_err_t bsp_notify_init(void);

/**
 * @brief Play a single note (non-blocking)
 *
 * @param[in] freq_hz        Frequency of the note in Hz
 * @param[in] duration_ms    Duration of the note in milliseconds
 * @param[in] volume_percent Volume level [0–100]
 */
void bsp_notify_note(uint32_t freq_hz, uint16_t duration_ms, uint8_t volume_percent);

/**
 * @brief Play a melody (non-blocking)
 *
 * @param[in] song           Pointer to melody array terminated with {0,0}
 * @param[in] volume_percent Volume level [0–100]
 */
bsp_buzzer_err_t bsp_notify_song(const melody_t *song, uint8_t volume_percent);

/**
 * @brief Set buzzer output volume
 *
 * @param[in] volume_percent Volume level [0–100]
 *
 * @return
 *  - BUZZER_OK         : Volume set successfully
 *  - BUZZER_ERR_PARAM  : Invalid parameter
 */
bsp_buzzer_err_t bsp_notify_set_volume(uint8_t volume_percent);

/**
 * @brief Stop current buzzer playback immediately
 *
 * @return
 *  - BUZZER_OK  : Operation successful
 *  - BUZZER_ERR : Error during stop operation
 */
bsp_buzzer_err_t bsp_notify_stop(void);

/**
 * @brief Check if buzzer is currently playing
 * @return true if buzzer is busy (playing note or melody), false otherwise
 */
bool bsp_notify_is_busy(void);

/**
 * @brief Handle buzzer playback state machine
 *
 * This function must be called periodically (non-blocking).
 * It processes the current buzzer state and advances through
 * notes and gaps of the active melody.
 *
 * @return
 *  - BUZZER_OK   : Operation successful
 *  - BUZZER_ERR  : Error occurred during buzzer operation
 */
bsp_buzzer_err_t bsp_notify_process(void);
#endif  //__BSP_NOTIFY_H
/* End of file -------------------------------------------------------- */

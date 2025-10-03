/**
 * @file       command_processor.h
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-8-20
 * @author     Phuong Mai
 *
 * @brief      <A brief description of the content of the file>
 *
 * @note
 */
/* Define to prevent recursive inclusion ------------------------------ */

#ifndef COMMAND_PROCESSOR_H
#define COMMAND_PROCESSOR_H

/* Includes ----------------------------------------------------------- */
/* Public defines ----------------------------------------------------- */
/* Public enumerate/structure ----------------------------------------- */
/* Public macros ------------------------------------------------------ */
/* Public variables --------------------------------------------------- */
/* Public function prototypes ----------------------------------------- */
/**
 * @brief Initialize command processor, RTC, navigation, and timer tasks.
 */
void app_command_init(void);

/**
 * @brief Periodic processing of timers, navigation, and HUD updates.
 */
void app_command_process(void);

#endif  // COMMAND_PROCESSOR_H
/* End of file -------------------------------------------------------- */

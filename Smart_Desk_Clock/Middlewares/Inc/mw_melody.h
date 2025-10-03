/**
 * @file       mw_melody.h
 * @copyright  Copyright (C) 2025 ITRVN.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-03
 * @author     Phuong Mai
 *
 * @brief      Declarations of melody data structures and predefined songs.
 *
 * @note       Used by Smart Desk Clock project for alarms, games, and effects.
 * @example    mw_melody.c
 *             Contains actual melody definitions (alarm_song, happy_birthday, etc.)
 */

/* Define to prevent recursive inclusion ------------------------------ */
#ifndef SRC_MELODY_H_
#define SRC_MELODY_H_

/* Includes ----------------------------------------------------------- */
#include "stdint.h"

/* Public enumerate/structure ----------------------------------------- */

/**
 * @brief  Data structure for a single melody note.
 */
typedef struct
{
  uint16_t freq;
  uint16_t duration;
} melody_t;

/* Public variables --------------------------------------------------- */
extern const melody_t alarm_song[];
extern const melody_t happy_birthday[];
extern const melody_t twinkle_twinkle[];
extern const melody_t aloha_oe[];
/* ---------- PONG background music ---------- */
extern const melody_t pong_action_loop[]; /* In-game loop */
extern const melody_t pong_start_sting[]; /* Game start */
extern const melody_t pong_gameover[];    /* Game over */
/* ---------- PONG sound effects (one-shot) ---------- */
extern const melody_t sfx_paddle_hit[];
extern const melody_t sfx_wall_hit[];
extern const melody_t sfx_score[];
extern const melody_t sfx_pause[];
extern const melody_t sfx_resume[];
extern const melody_t sfx_nav_select[];

#endif /* SRC_MELODY_H_ */
/* End of file -------------------------------------------------------- */

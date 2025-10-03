/**
 * @file       srv_pong_game.h
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.3
 * @date       2025-09-02
 * @author     Chinh Nguyen
 *
 * @brief      Pong game service layer (Single Player / Two Player).
 * @details    Provides game logic, scoring, and rendering for Pong game.
 *             Designed to integrate with navigation system and display HAL (BSP).
 *
 * Features:
 *  - Single player (vs AI) or two player (local PvP).
 *  - Two-player mode: first to 5 points wins.
 *  - Single-player mode: score by paddle hits.
 *  - Top/bottom borders prevent ball pass-through.
 *  - Score displayed only when a point is scored (out-of-bounds).
 *
 * Typical usage flow:
 * @code
 *   srv_pong_manager_t game;
 *   srv_pong_init(&game, SRV_PONG_MODE_TWO_PLAYER);
 *
 *   while (!game.game_stopped)
 *   {
 *     srv_pong_update(&game, nav_left_idx, nav_right_idx);
 *     srv_pong_render(&game);
 *   }
 * @endcode
 */

#ifndef __SRV_PONG_GAME_H
#define __SRV_PONG_GAME_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ----------------------------------------------------------- */
#include <stdbool.h>
#include <stdint.h>

  /* Exported typedefs -------------------------------------------------- */

  /**
   * @brief Pong game mode selection
   */
  typedef enum
  {
    SRV_PONG_MODE_SINGLE_PLAYER = 0, /*!< Player vs AI */
    SRV_PONG_MODE_TWO_PLAYER         /*!< Player vs Player */
  } srv_pong_mode_t;

  /**
   * @brief Paddle state
   */
  typedef struct
  {
    int     x_position; /*!< X coordinate (top-left corner) */
    int     y_position; /*!< Y coordinate (top-left corner) */
    uint8_t width;      /*!< Paddle width in pixels */
    uint8_t height;     /*!< Paddle height in pixels */
  } srv_pong_paddle_t;

  /**
   * @brief Ball state
   */
  typedef struct
  {
    int x_position; /*!< Ball X position (center) */
    int y_position; /*!< Ball Y position (center) */
    int x_velocity; /*!< Ball X velocity (pixels per update) */
    int y_velocity; /*!< Ball Y velocity (pixels per update) */
  } srv_pong_ball_t;

  /**
   * @brief Main Pong manager object
   */
  typedef struct
  {
    srv_pong_mode_t mode; /*!< Current game mode (single/two player) */

    srv_pong_paddle_t left_paddle;  /*!< Left paddle */
    srv_pong_paddle_t right_paddle; /*!< Right paddle */

    srv_pong_ball_t ball; /*!< Ball */

    bool round_ended; /*!< True if round ended */

    uint8_t left_score;  /*!< Current points for P1 (two-player) */
    uint8_t right_score; /*!< Current points for P2 (two-player) */

    uint16_t hit_count; /*!< Successful returns count (single-player) */
  } srv_pong_manager_t;

  /* Exported functions ------------------------------------------------- */

  /**
   * @brief  Initialize Pong game
   * @param  mgr  Pointer to game manager object
   * @param  mode Game mode selection
   */
  void srv_pong_init(srv_pong_manager_t *mgr, srv_pong_mode_t mode);

  /**
   * @brief  Reset round (scores kept, paddles/ball reset)
   * @param  mgr Pointer to game manager object
   */
  void srv_pong_reset_round(srv_pong_manager_t *mgr);

  /**
   * @brief  Update game logic
   * @param  mgr Pointer to game manager object
   * @param  left_paddle_index  Navigation index [0..10] for left paddle
   * @param  right_paddle_index Navigation index [0..10] for right paddle
   */
  void srv_pong_update(srv_pong_manager_t *mgr, uint8_t left_paddle_index, uint8_t right_paddle_index);

  /**
   * @brief  Render game field / score / end screen
   * @param  mgr Pointer to game manager object
   */
  void srv_pong_render(srv_pong_manager_t *mgr);

#ifdef __cplusplus
}
#endif

#endif /* __SRV_PONG_GAME_H */

/* End of file -------------------------------------------------------- */

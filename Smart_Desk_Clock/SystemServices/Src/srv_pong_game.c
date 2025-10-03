/**
 * @file       srv_pong_game.c
 * @copyright  Copyright (C) 2025 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.3
 * @date       2025-09-02
 * @author     Chinh Nguyen
 *
 * @brief      Pong implementation (Single Player/Two Player). Template-style,
 *             integrates with nav layer, managed via srv_pong_manager_t.
 *
 * @note
 * - Uses BSP display API:
 *   bsp_display_fill(...);
 *   bsp_display_fill_rectangle(x1,y1,x2,y2,color);
 *   bsp_display_fill_circle(x,y,r,color);
 *   bsp_display_set_cursor(x,y);
 *   bsp_display_write_string(str, Font_X, color);
 *   bsp_display_update_screen();
 * - left_paddle_index/right_paddle_index are 0..10 (NAVIGATION_MAX_INDEX).
 * - Single-player: score by hits; Two-player: first to 5 points wins.
 * - Borders at TOP_MARGIN and BOTTOM_MARGIN prevent ball pass-through.
 * - Score only displayed when a point is scored (out-of-bounds).
 *
 * Start/resume behavior:
 * - Full restart: call srv_pong_reset_round() (resets paddles & ball).
 * - Remove WIN/LOSE overlay: call srv_pong_clear_end_screen().
 * - Resume from PAUSE: set nav state to START, continue update/render.
 */

/* Includes ----------------------------------------------------------- */
#include "srv_pong_game.h"

#include "bsp_notify.h"
#include "mw_fonts.h"
#include "srv_display.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
/* Private defines ---------------------------------------------------- */
#define SCREEN_WIDTH         (SSD1306_WIDTH)  /* 128 pixels */
#define SCREEN_HEIGHT        (SSD1306_HEIGHT) /* 64 pixels */

#define PADDLE_WIDTH         (3)  /* Paddle width */
#define PADDLE_HEIGHT        (16) /* Paddle height */

#define BALL_RADIUS          (2)  /* Ball radius */
#define MAX_VELOCITY         (5)  /* Max ball velocity */
#define NAVIGATION_MAX_INDEX (10) /* Max nav index */

#define TOP_MARGIN           (2) /* Top border */
#define BOTTOM_MARGIN        (2) /* Bottom border */

#define WINNING_SCORE        (5) /* First to 5 wins */
#define M_PI                 3.14159265358979323846

/* Private function prototypes ---------------------------------------- */
static void  reset_paddles(srv_pong_manager_t *mgr);
static void  reset_ball(srv_pong_manager_t *mgr);
static float convert_index_to_y_position(uint8_t index, uint8_t paddle_height);
static int   clamp_value(int value, int min, int max);
static void  update_ai(srv_pong_manager_t *mgr);
static void  render_game_field(srv_pong_manager_t *mgr);
static void  render_end_screen(srv_pong_manager_t *mgr);

/* Function definitions ----------------------------------------------- */
void srv_pong_init(srv_pong_manager_t *mgr, srv_pong_mode_t mode)
{
  srand(HAL_GetTick());
  mgr->mode        = mode;
  mgr->round_ended = false;
  mgr->left_score  = 0;
  mgr->right_score = 0;
  mgr->hit_count   = 0;

  reset_paddles(mgr);
  reset_ball(mgr);

  bsp_display_fill(BLACK);
  render_game_field(mgr);
  bsp_display_update_screen();
}

void srv_pong_reset_round(srv_pong_manager_t *mgr)
{
  if (mgr->mode == SRV_PONG_MODE_SINGLE_PLAYER)
  {
    reset_paddles(mgr);
    reset_ball(mgr);
    mgr->hit_count = 0;
  }
  else
  {
    reset_paddles(mgr);
    reset_ball(mgr);
    mgr->round_ended = false;
  }

  if (mgr->left_score >= WINNING_SCORE || mgr->right_score >= WINNING_SCORE)
  {
    reset_paddles(mgr);
    reset_ball(mgr);
    mgr->left_score  = 0;
    mgr->right_score = 0;
    mgr->round_ended = false;
  }

  bsp_notify_song(pong_start_sting, 90);
}

void srv_pong_update(srv_pong_manager_t *mgr, uint8_t left_paddle_index, uint8_t right_paddle_index)
{
  if (mgr->round_ended)
    return;

  /* Update paddles */
  mgr->left_paddle.y_position =
    clamp_value((int) convert_index_to_y_position(left_paddle_index, mgr->left_paddle.height), TOP_MARGIN,
                SCREEN_HEIGHT - BOTTOM_MARGIN - mgr->left_paddle.height);

  if (mgr->mode == SRV_PONG_MODE_TWO_PLAYER)
  {
    mgr->right_paddle.y_position =
      clamp_value((int) convert_index_to_y_position(right_paddle_index, mgr->right_paddle.height), TOP_MARGIN,
                  SCREEN_HEIGHT - BOTTOM_MARGIN - mgr->right_paddle.height);
  }
  else
  {
    update_ai(mgr);
  }

  /* Update ball */
  mgr->ball.x_position += mgr->ball.x_velocity;
  mgr->ball.y_position += mgr->ball.y_velocity;

  /* Wall collision */
  if (mgr->ball.y_position <= BALL_RADIUS + TOP_MARGIN)
  {
    mgr->ball.y_position = BALL_RADIUS + TOP_MARGIN;
    mgr->ball.y_velocity = -mgr->ball.y_velocity;
    mgr->ball.y_velocity = clamp_value(mgr->ball.y_velocity, -MAX_VELOCITY, MAX_VELOCITY);
    bsp_notify_song(sfx_wall_hit, 80);
  }
  else if (mgr->ball.y_position >= SCREEN_HEIGHT - BOTTOM_MARGIN - BALL_RADIUS)
  {
    mgr->ball.y_position = SCREEN_HEIGHT - BOTTOM_MARGIN - BALL_RADIUS;
    mgr->ball.y_velocity = -mgr->ball.y_velocity;
    mgr->ball.y_velocity = clamp_value(mgr->ball.y_velocity, -MAX_VELOCITY, MAX_VELOCITY);
    bsp_notify_song(sfx_wall_hit, 80);
  }

  /* Clamp ball position */
  mgr->ball.x_position = clamp_value(mgr->ball.x_position, BALL_RADIUS, SCREEN_WIDTH - BALL_RADIUS - 1);
  mgr->ball.y_position =
    clamp_value(mgr->ball.y_position, BALL_RADIUS + TOP_MARGIN, SCREEN_HEIGHT - BOTTOM_MARGIN - BALL_RADIUS);

  /* Paddle collision */
  if (mgr->ball.x_velocity < 0)
  {
    int paddle_right = mgr->left_paddle.x_position + mgr->left_paddle.width;
    if (mgr->ball.x_position - BALL_RADIUS <= paddle_right
        && mgr->ball.y_position >= mgr->left_paddle.y_position
        && mgr->ball.y_position <= mgr->left_paddle.y_position + mgr->left_paddle.height)
    {
      mgr->ball.x_position = paddle_right + BALL_RADIUS;
      mgr->ball.x_velocity = -mgr->ball.x_velocity;
      int relative = mgr->ball.y_position - (mgr->left_paddle.y_position + mgr->left_paddle.height / 2);
      mgr->ball.y_velocity += relative / (mgr->left_paddle.height / 6 + 1);
      mgr->ball.y_velocity = clamp_value(mgr->ball.y_velocity, -MAX_VELOCITY, MAX_VELOCITY);
      bsp_notify_song(sfx_paddle_hit, 80);
      if (mgr->mode == SRV_PONG_MODE_SINGLE_PLAYER)
        mgr->hit_count++;
    }
  }

  if (mgr->ball.x_velocity > 0)
  {
    int paddle_left = mgr->right_paddle.x_position;
    if (mgr->ball.x_position + BALL_RADIUS >= paddle_left
        && mgr->ball.y_position >= mgr->right_paddle.y_position
        && mgr->ball.y_position <= mgr->right_paddle.y_position + mgr->right_paddle.height)
    {
      mgr->ball.x_position = paddle_left - BALL_RADIUS;
      mgr->ball.x_velocity = -mgr->ball.x_velocity;
      int relative = mgr->ball.y_position - (mgr->right_paddle.y_position + mgr->right_paddle.height / 2);
      mgr->ball.y_velocity += relative / (mgr->right_paddle.height / 6 + 1);
      mgr->ball.y_velocity = clamp_value(mgr->ball.y_velocity, -MAX_VELOCITY, MAX_VELOCITY);
      bsp_notify_song(sfx_paddle_hit, 80);
    }
  }

  /* Out-of-bounds = score */
  if (mgr->mode == SRV_PONG_MODE_SINGLE_PLAYER)
  {
    if (mgr->ball.x_position <= BALL_RADIUS)
    {
      mgr->round_ended = true;
      bsp_notify_song(pong_gameover, 80);
    }
    else if (mgr->ball.x_position >= SCREEN_WIDTH - BALL_RADIUS - 1)
    {
      reset_ball(mgr);
      mgr->hit_count++;
    }
  }
  else
  {
    if (mgr->ball.x_position <= BALL_RADIUS)
    {
      mgr->right_score++;
      mgr->round_ended = true;
      bsp_notify_song(pong_gameover, 80);
    }
    else if (mgr->ball.x_position >= SCREEN_WIDTH - BALL_RADIUS - 1)
    {
      mgr->left_score++;
      mgr->round_ended = true;
      bsp_notify_song(pong_gameover, 80);
    }
  }
}

void srv_pong_render(srv_pong_manager_t *mgr)
{
  bsp_display_fill(BLACK);

  if (!mgr->round_ended)
  {
    render_game_field(mgr);
  }
  else
  {
    render_end_screen(mgr);
  }

  bsp_display_update_screen();
}

/* Private helpers ---------------------------------------------------- */
static void reset_paddles(srv_pong_manager_t *mgr)
{
  mgr->left_paddle.width      = PADDLE_WIDTH;
  mgr->left_paddle.height     = PADDLE_HEIGHT;
  mgr->left_paddle.x_position = 3;
  mgr->left_paddle.y_position = (int) convert_index_to_y_position(5, mgr->left_paddle.height);

  mgr->right_paddle.width      = PADDLE_WIDTH;
  mgr->right_paddle.height     = PADDLE_HEIGHT;
  mgr->right_paddle.x_position = SCREEN_WIDTH - mgr->right_paddle.width - 3;
  mgr->right_paddle.y_position = (int) convert_index_to_y_position(5, mgr->right_paddle.height);
}

static void reset_ball(srv_pong_manager_t *mgr)
{
  mgr->ball.x_position = SCREEN_WIDTH / 2;
  mgr->ball.y_position = SCREEN_HEIGHT / 2;

  float angle;
  do
  {
    angle = (rand() % 360) * (M_PI / 180.0f);
  } while (fabs(cosf(angle)) < 0.2f);

  float speed = MAX_VELOCITY;

  mgr->ball.x_velocity = (int) (cosf(angle) * speed);
  mgr->ball.y_velocity = (int) (sinf(angle) * speed);

  if (mgr->ball.x_velocity == 0)
    mgr->ball.x_velocity = (rand() & 1) ? 1 : -1;
  if (mgr->ball.y_velocity == 0)
    mgr->ball.y_velocity = (rand() & 1) ? 1 : -1;

  mgr->round_ended = false;
}

static float convert_index_to_y_position(uint8_t index, uint8_t paddle_height)
{
  if (index > NAVIGATION_MAX_INDEX)
    index = NAVIGATION_MAX_INDEX;
  float range = SCREEN_HEIGHT - paddle_height - TOP_MARGIN - BOTTOM_MARGIN + 1;
  return TOP_MARGIN + (index * range) / (float) NAVIGATION_MAX_INDEX;
}

static int clamp_value(int value, int min, int max)
{
  if (value < min)
    return min;
  if (value > max)
    return max;
  return value;
}

static void update_ai(srv_pong_manager_t *mgr)
{
  int distance = mgr->right_paddle.x_position - mgr->ball.x_position;
  int target   = mgr->ball.y_position + mgr->ball.y_velocity * distance / abs(mgr->ball.x_velocity);
  target       = clamp_value(target - mgr->right_paddle.height / 2, TOP_MARGIN,
                             SCREEN_HEIGHT - BOTTOM_MARGIN - mgr->right_paddle.height);

  int speed = abs(mgr->ball.y_velocity) > 1 ? abs(mgr->ball.y_velocity) : 2;
  if (target > mgr->right_paddle.y_position + speed)
    mgr->right_paddle.y_position += speed;
  else if (target < mgr->right_paddle.y_position - speed)
    mgr->right_paddle.y_position -= speed;

  mgr->right_paddle.y_position = clamp_value(mgr->right_paddle.y_position, TOP_MARGIN,
                                             SCREEN_HEIGHT - BOTTOM_MARGIN - mgr->right_paddle.height);
}

static void render_game_field(srv_pong_manager_t *mgr)
{
  /* Draw borders */
  bsp_display_fill_rectangle(0, 0, SCREEN_WIDTH - 1, TOP_MARGIN - 1, WHITE);
  bsp_display_fill_rectangle(0, SCREEN_HEIGHT - BOTTOM_MARGIN, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, WHITE);

  /* Draw paddles */
  bsp_display_fill_rectangle((uint8_t) mgr->left_paddle.x_position, (uint8_t) mgr->left_paddle.y_position,
                             (uint8_t) (mgr->left_paddle.x_position + mgr->left_paddle.width - 1),
                             (uint8_t) (mgr->left_paddle.y_position + mgr->left_paddle.height - 1), WHITE);

  bsp_display_fill_rectangle((uint8_t) mgr->right_paddle.x_position, (uint8_t) mgr->right_paddle.y_position,
                             (uint8_t) (mgr->right_paddle.x_position + mgr->right_paddle.width - 1),
                             (uint8_t) (mgr->right_paddle.y_position + mgr->right_paddle.height - 1), WHITE);

  /* Draw ball */
  bsp_display_fill_circle((uint8_t) mgr->ball.x_position, (uint8_t) mgr->ball.y_position, BALL_RADIUS, WHITE);
}

static void render_end_screen(srv_pong_manager_t *mgr)
{
  if (mgr->mode == SRV_PONG_MODE_SINGLE_PLAYER)
  {
    srv_display_pong_score_1P(mgr->hit_count);
  }
  else
  {
    srv_display_pong_scores(mgr->left_score, mgr->right_score);
    if (mgr->left_score >= WINNING_SCORE)
    {
      srv_display_pong_win_p1();
    }
    else if (mgr->right_score >= WINNING_SCORE)
    {
      srv_display_pong_win_p2();
    }
  }
}

/* End of file -------------------------------------------------------- */

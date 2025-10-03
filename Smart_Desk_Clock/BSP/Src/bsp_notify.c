/**
 * @file       bsp_notify.c
 * @copyright  Copyright (C) 2019 ITRVN. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-8-10
 * @author     Phuong Mai
 * @brief      BSP Notify: play tones or melodies via buzzer for system events.
 */
/* Includes ----------------------------------------------------------- */
#include "bsp_notify.h"
/* Private defines ---------------------------------------------------- */
#define TIMER_CLK_HZ     96000000u
#define TIM_CH           TIM_CHANNEL_3
#define NOTE_ON_PCT      90u
#define NOTE_REST_MIN_MS 6u

/* Private enumerate/structure ---------------------------------------- */
/**
 * @brief State machine structure for non-blocking music playback
 *
 * This structure maintains the current state of melody playback, including
 * timing information, current position in the melody, and playback status.
 * Used by bsp_notify_process() to handle note transitions without blocking.
 */
typedef struct
{
  const melody_t *current_song;     // Pointer to the melody being played
  uint16_t        note_index;       // Current note index in the melody
  uint32_t        start_tick;       // Start time of current phase (note/gap)
  uint16_t        note_duration;    // Duration to play the current note (ms)
  uint16_t        gap_duration;     // Duration of silence after note (ms)
  uint8_t         volume;           // Volume level for current playback (0-100)
  bool            is_playing_note;  // True: playing note, False: in gap
  bool            is_busy;          // True: playback active, False: idle
} notify_state_t;
/* Private macros ----------------------------------------------------- */
/* Public variables --------------------------------------------------- */
extern TIM_HandleTypeDef htim5;

/* Private variables -------------------------------------------------- */
static buzzer_t       buz;
static buzzer_param_t buz_param;
static notify_state_t state = { 0 };

/* Private function prototypes ---------------------------------------- */
static bool buz_set_pwm(uint32_t freq_hz, uint8_t duty_percent);
static void buz_tim_parameter(uint16_t psc, uint32_t arr, uint32_t ccr);
static void buz_stop(void);
static bool buz_start(void);

/* Function definitions ----------------------------------------------- */
bsp_buzzer_err_t bsp_notify_init(void)
{
  buz.set_pwm = buz_set_pwm;
  buz.start   = buz_start;
  buz.stop    = buz_stop;
  return buzzer_init(&buz_param, &buz);
}

bsp_buzzer_err_t bsp_notify_set_volume(uint8_t volume_percent)
{
  return buzzer_set_volume(&buz_param, volume_percent);
}
bsp_buzzer_err_t bsp_notify_stop(void)
{
  // Reset state machine
  state.current_song    = NULL;
  state.note_index      = 0;
  state.start_tick      = 0;
  state.note_duration   = 0;
  state.gap_duration    = 0;
  state.volume          = 0;
  state.is_playing_note = false;
  state.is_busy         = false;

  return buzzer_off(&buz_param);
}

void bsp_notify_note(uint32_t freq_hz, uint16_t duration_ms, uint8_t volume_percent)
{
  bsp_notify_stop();

  if (volume_percent > 100)
    volume_percent = 100;

  state.note_duration = (duration_ms * NOTE_ON_PCT) / 100u;
  state.gap_duration  = duration_ms - state.note_duration;
  if (state.gap_duration < NOTE_REST_MIN_MS)
    state.gap_duration = NOTE_REST_MIN_MS;

  state.volume          = volume_percent;
  state.start_tick      = HAL_GetTick();
  state.is_busy         = true;
  state.is_playing_note = true;

  if (freq_hz > 0 && volume_percent > 0)
  {
    buzzer_set_volume(&buz_param, volume_percent);
    buzzer_tone(&buz_param, freq_hz);
  }
}

bsp_buzzer_err_t bsp_notify_song(const melody_t *song, uint8_t volume_percent)
{
  if (song == NULL)
    return BSP_BUZZER_ERR_PARAM;

  bsp_notify_stop();

  state.current_song = song;
  state.note_index   = 0;
  state.volume       = volume_percent;
  state.is_busy      = true;

  if (song[0].freq || song[0].duration)
  {
    bsp_notify_note(song[0].freq, song[0].duration, volume_percent);
    state.current_song = song;
    state.note_index   = 0;
    state.is_busy      = true;
  }
  return BSP_BUZZER_OK;
}
bool bsp_notify_is_busy(void)
{
  return state.is_busy;
}
bsp_buzzer_err_t bsp_notify_process(void)
{
  // If buzzer is idle, nothing to do
  if (!state.is_busy)
    return BUZZER_OK;

  uint32_t elapsed = HAL_GetTick() - state.start_tick;

  if (state.is_playing_note)
  {
    // Currently playing a note
    if (elapsed >= state.note_duration)
    {
      // Turn off buzzer after note duration
      if (buzzer_off(&buz_param) != BUZZER_OK)
      {
        // Stop on error
        bsp_notify_stop();
        return BUZZER_ERR;
      }
      state.is_playing_note = false;
      state.start_tick      = HAL_GetTick();
    }
  }
  else
  {
    // Currently in a gap between notes
    if (elapsed >= state.gap_duration)
    {
      if (state.current_song)
      {
        // Move to the next note in the melody
        state.note_index++;
        const melody_t *next = &state.current_song[state.note_index];

        if (next->freq || next->duration)
        {
          // Prepare next note
          state.note_duration = (next->duration * NOTE_ON_PCT) / 100u;
          state.gap_duration  = next->duration - state.note_duration;

          // Ensure minimal gap between notes
          if (state.gap_duration < NOTE_REST_MIN_MS)
            state.gap_duration = NOTE_REST_MIN_MS;

          state.start_tick      = HAL_GetTick();
          state.is_playing_note = true;

          // Start buzzer tone if frequency and volume are valid
          if (next->freq > 0 && state.volume > 0)
          {
            if (buzzer_tone(&buz_param, next->freq) != BUZZER_OK)
            {
              // Stop on error
              bsp_notify_stop();
              return BUZZER_ERR;
            }
          }
        }
        else
        {
          // End of song marker {0,0}
          state.is_busy      = false;
          state.current_song = NULL;
        }
      }
      else
      {
        // Single note finished
        state.is_busy = false;
      }
    }
  }

  return BUZZER_OK;
}

/* Private definitions ----------------------------------------------- */

#ifdef v1_0
static bool buz_set_pwm(uint32_t freq_hz, uint8_t duty_percent)
{
  if (freq_hz == 0)
    return false;
  if (duty_percent > 100)
    duty_percent = 100;

  const uint32_t timer_clk = 96000000u;
  uint16_t       prescaler = 0;
  uint32_t       arr       = 0;

  for (prescaler = 0; prescaler < 0xFFFFu; ++prescaler)
  {
    uint32_t temp_clk = timer_clk / (prescaler + 1u);
    arr               = temp_clk / freq_hz;
    if (arr >= 100u && arr <= 60000u)
      break;
  }
  if (arr < 2u)
    arr = 2u;

  uint32_t ccr = ((arr - 1u) * duty_percent) / 100u;
  if (ccr >= arr)
    ccr = arr - 1u;

  __HAL_TIM_SET_PRESCALER(&htim5, prescaler);
  __HAL_TIM_SET_AUTORELOAD(&htim5, arr - 1u);
  __HAL_TIM_SET_COMPARE(&htim5, TIM_CH, ccr);
  __HAL_TIM_SET_COUNTER(&htim5, 0u);
  (void) HAL_TIM_GenerateEvent(&htim5, TIM_EVENTSOURCE_UPDATE);
  return true;
}
#else
static bool buz_set_pwm(uint32_t freq_hz, uint8_t duty_percent)
{
  if (freq_hz == 0)
    return false;
  if (duty_percent > 100)
    duty_percent = 100;

  const uint32_t timer_clk = 96000000u;

  uint32_t psc = 0;
  uint32_t arr = timer_clk / freq_hz;

  while (arr > 0xFFFFFFFFu && psc < 0xFFFFu)
  {
    psc++;
    arr = timer_clk / ((psc + 1u) * freq_hz);
  }

  if (arr < 2u)
    arr = 2u;

  uint32_t ccr = ((arr - 1u) * duty_percent) / 100u;
  if (ccr >= arr)
    ccr = arr - 1u;

  buz_tim_parameter(psc, arr, ccr);

  return true;
}
#endif
static bool buz_start(void)
{
  return (HAL_TIM_PWM_Start(&htim5, TIM_CH) == HAL_OK);
}
static void buz_stop(void)
{
  HAL_TIM_PWM_Stop(&htim5, TIM_CH);
}
static void buz_tim_parameter(uint16_t psc, uint32_t arr, uint32_t ccr)
{
  __HAL_TIM_SET_PRESCALER(&htim5, psc);

  __HAL_TIM_SET_AUTORELOAD(&htim5, arr - 1U);

  __HAL_TIM_SET_COMPARE(&htim5, TIM_CH, ccr);

  __HAL_TIM_SET_COUNTER(&htim5, 0U);

  (void) HAL_TIM_GenerateEvent(&htim5, TIM_EVENTSOURCE_UPDATE);
}

/* End of file -------------------------------------------------------- */

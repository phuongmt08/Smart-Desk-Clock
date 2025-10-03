/**
 * @file       mw_struct_cbuffer.c
 * @copyright  Copyright (C) 2025 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-19
 * @author     Chinh Nguyen
 *
 * @brief      Middleware Circular Buffer (Implementation)
 *
 * @details    Generic circular buffer for fixed-size structures.
 *             Supports write, read, reset, count, and bulk read operations.
 *             Automatically overwrites oldest data when full.
 */

/* Includes ----------------------------------------------------------- */
#include "mw_struct_cbuffer.h"

#include <string.h>

/* Private defines ---------------------------------------------------- */
/* Not used */

/* Private enumerate/structure ---------------------------------------- */
/* Not used */

/* Private macros ----------------------------------------------------- */
/* Not used */

/* Private variables -------------------------------------------------- */
/* Not used */

/* Private function prototypes ---------------------------------------- */
/* Not used */

/* Public function definitions ---------------------------------------- */
void mw_struct_cbuffer_init(mw_struct_cbuffer_t *cb, void *buffer, uint32_t elem_size, uint32_t capacity)
{
  if (!cb || !buffer || elem_size == 0 || capacity == 0)
    return;

  cb->buffer    = buffer;
  cb->elem_size = elem_size;
  cb->capacity  = capacity;
  cb->write_idx = 0;
  cb->read_idx  = 0;
  cb->count     = 0;
}

bool mw_struct_cbuffer_write(mw_struct_cbuffer_t *cb, const void *element)
{
  if (!cb || !cb->buffer || !element)
    return false;

  /* Write element to buffer */
  uint8_t *dest = (uint8_t *) cb->buffer + (cb->write_idx * cb->elem_size);
  memcpy(dest, element, cb->elem_size);

  /* Update indices */
  cb->write_idx = (cb->write_idx + 1) % cb->capacity;
  if (cb->count < cb->capacity)
  {
    cb->count++;
  }
  else
  {
    /* Buffer full, overwrite oldest element */
    cb->read_idx = (cb->read_idx + 1) % cb->capacity;
  }
  return true;
}

bool mw_struct_cbuffer_read(mw_struct_cbuffer_t *cb, void *element)
{
  if (!cb || !cb->buffer || !element || cb->count == 0)
    return false;

  /* Read element from buffer */
  uint8_t *src = (uint8_t *) cb->buffer + (cb->read_idx * cb->elem_size);
  memcpy(element, src, cb->elem_size);

  /* Update indices */
  cb->read_idx = (cb->read_idx + 1) % cb->capacity;
  cb->count--;
  return true;
}

void mw_struct_cbuffer_reset(mw_struct_cbuffer_t *cb)
{
  if (!cb)
    return;
  cb->write_idx = 0;
  cb->read_idx  = 0;
  cb->count     = 0;
}

uint32_t mw_struct_cbuffer_count(const mw_struct_cbuffer_t *cb)
{
  if (!cb)
    return 0;
  return cb->count;
}

bool mw_struct_cbuffer_read_all(const mw_struct_cbuffer_t *cb, void *elements, uint32_t count)
{
  if (!cb || !cb->buffer || !elements || count > cb->count)
    return false;

  uint32_t current_idx = cb->read_idx;
  for (uint32_t i = 0; i < count; i++)
  {
    uint8_t *src  = (uint8_t *) cb->buffer + (current_idx * cb->elem_size);
    uint8_t *dest = (uint8_t *) elements + (i * cb->elem_size);
    memcpy(dest, src, cb->elem_size);
    current_idx = (current_idx + 1) % cb->capacity;
  }
  return true;
}

/* Private function definitions --------------------------------------- */
/* Not used */

/* End of file -------------------------------------------------------- */

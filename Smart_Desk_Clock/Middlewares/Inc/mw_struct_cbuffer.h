/**
 * @file       mw_struct_cbuffer.h
 * @copyright  Copyright (C) 2025 Fiot. All rights reserved.
 * @license    This project is released under the Fiot License.
 * @version    1.0.0
 * @date       2025-08-19
 * @author     Chinh Nguyen
 *
 * @brief      Middleware Circular Buffer (struct-based)
 *
 * @details    Provides a generic circular buffer implementation for fixed-size
 *             structures (e.g., sensor_sample_t). Supports write, read, reset,
 *             and count operations, as well as bulk read without advancing
 *             indices.
 */

#ifndef MW_STRUCT_CBUFFER_H
#define MW_STRUCT_CBUFFER_H

/* Includes ----------------------------------------------------------- */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Public defines ----------------------------------------------------- */
/* Not used */

/* Public enumerate/structure ----------------------------------------- */
/**
 * @brief Circular buffer structure for storing fixed-size elements.
 */
typedef struct
{
  void    *buffer;    /*!< Pointer to backing array (e.g., sensor_sample_t[]) */
  uint32_t elem_size; /*!< Size of each element in bytes (e.g., sizeof(sensor_sample_t)) */
  uint32_t capacity;  /*!< Maximum number of elements in the buffer */
  uint32_t write_idx; /*!< Index for the next write */
  uint32_t read_idx;  /*!< Index for the next read */
  uint32_t count;     /*!< Number of elements currently stored */
} mw_struct_cbuffer_t;

/* Public macros ------------------------------------------------------ */
/* Not used */

/* Public variables --------------------------------------------------- */
/* Not used */

/* Public function prototypes ----------------------------------------- */
/**
 * @brief  Initializes the circular buffer.
 *
 * @param[in,out] cb        Pointer to the circular buffer structure
 * @param[in]     buffer    Pointer to the backing array
 * @param[in]     elem_size Size of each element (e.g., sizeof(sensor_sample_t))
 * @param[in]     capacity  Maximum number of elements in the buffer
 */
void mw_struct_cbuffer_init(mw_struct_cbuffer_t *cb, void *buffer, uint32_t elem_size, uint32_t capacity);

/**
 * @brief  Writes an element to the buffer.
 *
 * @param[in,out] cb      Pointer to the circular buffer
 * @param[in]     element Pointer to the element to write
 *
 * @retval true   Write successful
 * @retval false  Buffer is NULL
 */
bool mw_struct_cbuffer_write(mw_struct_cbuffer_t *cb, const void *element);

/**
 * @brief  Reads an element from the buffer.
 *
 * @param[in,out] cb      Pointer to the circular buffer
 * @param[out]    element Pointer to store the read element
 *
 * @retval true   Read successful
 * @retval false  Buffer is empty or NULL
 */
bool mw_struct_cbuffer_read(mw_struct_cbuffer_t *cb, void *element);

/**
 * @brief  Resets the buffer (clears all elements).
 *
 * @param[in,out] cb Pointer to the circular buffer
 */
void mw_struct_cbuffer_reset(mw_struct_cbuffer_t *cb);

/**
 * @brief  Returns the number of elements in the buffer.
 *
 * @param[in] cb Pointer to the circular buffer
 *
 * @return Current number of elements, or 0 if buffer is NULL
 */
uint32_t mw_struct_cbuffer_count(const mw_struct_cbuffer_t *cb);

/**
 * @brief  Reads all elements into an array without advancing read index.
 *
 * @param[in]  cb       Pointer to the circular buffer
 * @param[out] elements Pointer to destination array (must hold at least `count` elements)
 * @param[in]  count    Number of elements to read (must not exceed current count)
 *
 * @retval true   Read successful
 * @retval false  Invalid parameters
 */
bool mw_struct_cbuffer_read_all(const mw_struct_cbuffer_t *cb, void *elements, uint32_t count);

#endif /* MW_STRUCT_CBUFFER_H */

/* End of file -------------------------------------------------------- */

/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file vector_serializer.c
 * @brief A vector as JSON: an array of its numbers.
 */

#include <stddef.h>
#include <json_status_codes.h>
#include <json_tree.h>
#include <matrixmath.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"
#include "refusal.h"

/** {@inheritdoc} */
struct json* vector_to_json(const struct vector *vector) {
  return vector_has_values(vector) ? json_numbers(vector->items, vector->count) : NULL;
}

/**
 * Create a vector from a JSON array.
 *
 * @param const struct json *array
 *   The array, or NULL.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return struct vector*
 *   The vector, or NULL.
 */
static struct vector* read_vector(const struct json *array, struct json_error *reason) {
  size_t count = serializer_internal_count_elements(array, 0, reason);
  if (count == 0) {
    return NULL;
  }
  struct vector *vector = vector_create(count);
  if (vector == NULL) {
    serializer_internal_refuse_without_memory(reason);
    return NULL;
  }
  if (!serializer_internal_read_numbers(array, 0, vector->items, reason)) {
    vector_destroy(&vector);
  }
  return vector;
}

/** {@inheritdoc} */
struct vector* vector_from_json(const struct json *array, struct json_error *error) {
  struct json_error reason = {.status = JSON_OK};
  struct vector *vector = read_vector(array, &reason);
  serializer_internal_give_reason(&reason, error);
  return vector;
}

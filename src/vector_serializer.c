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
 * @brief A vector as JSON: an array of its numbers. First as a node, then as a text.
 */

#include <stddef.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"

/** {@inheritdoc} */
struct json* vector_to_json(const struct vector *vector) {
  // libmatrixmath gives no place in a vector without values, as it creates none for the reader.
  const double *values = vector_get(vector, 0);
  if (values == NULL) {
    return NULL;
  }
  return serializer_internal_numbers_to_json(values, vector->count);
}

/** {@inheritdoc} */
struct vector* vector_from_json(const struct json *array) {
  // Something else than an array has 0 elements, and so has an empty one. No vector has 0 elements.
  int count = serializer_internal_count_elements(array);
  struct vector *vector = vector_create(count);
  if (vector == NULL) {
    return NULL;
  }
  double *values = vector_get(vector, 0);
  if (serializer_internal_numbers_from_json(array, values) != 0) {
    vector_destroy(vector);
    return NULL;
  }
  return vector;
}

/** {@inheritdoc} */
char* vector_serialize(const struct vector *vector) {
  struct json *array = vector_to_json(vector);
  char *text = json_encode(array);
  json_destroy(array);
  return text;
}

/** {@inheritdoc} */
struct vector* vector_unserialize(const char *text) {
  struct json *array = json_decode(text);
  struct vector *vector = vector_from_json(array);
  json_destroy(array);
  return vector;
}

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
 * @file json_texts.c
 * @brief Write a vector or a matrix as a whole JSON text, and read it back, for the tests.
 */

#include <stddef.h>
#include <json_status_codes.h>
#include <json_text.h>
#include <json_tree.h>
#include <matrixmath.h>
#include "../include/matrixmath_serializer.h"
#include "json_texts.h"

/** {@inheritdoc} */
char* write_vector_text(const struct vector *vector, struct json_error *error) {
  struct json *array = vector_to_json(vector);
  char *text = json_encode(array, error);
  json_destroy(&array);
  return text;
}

/** {@inheritdoc} */
struct vector* read_vector_text(const char *text, struct json_error *error) {
  struct json *array = json_decode(text, error);
  if (array == NULL) {
    return NULL;
  }
  struct vector *vector = vector_from_json(array, error);
  json_destroy(&array);
  return vector;
}

/** {@inheritdoc} */
char* write_matrix_text(const struct matrix *matrix, struct json_error *error) {
  struct json *array = matrix_to_json(matrix);
  char *text = json_encode(array, error);
  json_destroy(&array);
  return text;
}

/** {@inheritdoc} */
struct matrix* read_matrix_text(const char *text, struct json_error *error) {
  struct json *array = json_decode(text, error);
  if (array == NULL) {
    return NULL;
  }
  struct matrix *matrix = matrix_from_json(array, error);
  json_destroy(&array);
  return matrix;
}

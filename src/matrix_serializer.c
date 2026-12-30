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
 * @file matrix_serializer.c
 * @brief A matrix as JSON: an array of its rows, each of them an array of numbers. First as a node,
 *   then as a text.
 */

#include <stddef.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"

/** {@inheritdoc} */
struct json* matrix_to_json(const struct matrix *matrix) {
  // libmatrixmath gives no place in a matrix without values, as it creates none for the reader.
  if (matrix_get(matrix, 0, 0) == NULL) {
    return NULL;
  }
  struct json *array = json_array();
  int status = 0;
  for (int i = 0; i < matrix->rows && status == 0; i++) {
    // The values of a row stand one after the other.
    const double *values = matrix_get(matrix, i, 0);
    struct json *row = serializer_internal_numbers_to_json(values, matrix->columns);
    status = json_array_add(array, row);
  }
  if (status != 0) {
    json_destroy(array);
    return NULL;
  }
  return array;
}

/**
 * Tell whether every row has the same number of elements.
 *
 * @param const struct json *first_row
 *   The first row of the matrix, or NULL when there is none.
 * @param int column_count
 *   The number that each row needs.
 *
 * @return int
 *   1 when each row has as many elements. Otherwise 0.
 */
static int rows_have_columns(const struct json *first_row, int column_count) {
  for (const struct json *row = first_row; row != NULL; row = json_next(row)) {
    if (serializer_internal_count_elements(row) != column_count) {
      return 0;
    }
  }
  return 1;
}

/**
 * Create a matrix from rows that have the same number of elements.
 *
 * @param const struct json *first_row
 *   The first row, or NULL when there is none.
 * @param int row_count
 *   The number of rows.
 * @param int column_count
 *   The number of elements in each of them.
 *
 * @return struct matrix*
 *   The matrix. NULL when a count is 0, when an element is no number, or without memory.
 */
static struct matrix* read_rows(const struct json *first_row, int row_count, int column_count) {
  struct matrix *matrix = matrix_create(row_count, column_count);
  if (matrix == NULL) {
    return NULL;
  }
  int index = 0;
  int status = 0;
  for (const struct json *row = first_row; row != NULL && status == 0; row = json_next(row)) {
    double *values = matrix_get(matrix, index, 0);
    status = serializer_internal_numbers_from_json(row, values);
    index++;
  }
  if (status != 0) {
    matrix_destroy(matrix);
    return NULL;
  }
  return matrix;
}

/** {@inheritdoc} */
struct matrix* matrix_from_json(const struct json *array) {
  // Something else than an array has 0 rows, and so has an empty one. No matrix has 0 rows.
  int row_count = serializer_internal_count_elements(array);

  // The first row says how many columns there are.
  const struct json *first_row = json_first_child(array);
  int column_count = serializer_internal_count_elements(first_row);
  if (!rows_have_columns(first_row, column_count)) {
    return NULL;
  }
  return read_rows(first_row, row_count, column_count);
}

/** {@inheritdoc} */
char* matrix_serialize(const struct matrix *matrix) {
  struct json *array = matrix_to_json(matrix);
  char *text = json_encode(array);
  json_destroy(array);
  return text;
}

/** {@inheritdoc} */
struct matrix* matrix_unserialize(const char *text) {
  struct json *array = json_decode(text);
  struct matrix *matrix = matrix_from_json(array);
  json_destroy(array);
  return matrix;
}

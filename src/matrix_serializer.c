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
 * @brief A matrix as JSON: an array of its rows, each of them an array of numbers.
 */

#include <stddef.h>
#include <json_status_codes.h>
#include <json_tree.h>
#include <matrixmath.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"
#include "refusal.h"

/** {@inheritdoc} */
struct json* matrix_to_json(const struct matrix *matrix) {
  if (!matrix_has_values(matrix)) {
    return NULL;
  }
  struct json *array = json_array();
  for (size_t row = 0; row < matrix->row_count; row++) {
    const double *values = matrix_view_row(matrix, row);
    struct json *numbers = json_numbers(values, matrix->column_count);
    json_array_add(array, numbers);
  }

  // A row without memory is missing in the array. So is every row when the array itself is missing.
  if (json_count(array) != matrix->row_count) {
    json_destroy(&array);
  }
  return array;
}

/**
 * Count the elements of a row, which has to have as many as the first one.
 *
 * @param const struct json *node
 *   The row.
 * @param size_t row
 *   Its number, from 1.
 * @param size_t column_count
 *   How many elements it needs.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return size_t
 *   Their number. 0 when the row is no array, when it is empty, or when it has another length.
 */
static size_t count_row(const struct json *node, size_t row, size_t column_count, struct json_error *reason) {
  size_t count = serializer_internal_count_elements(node, row, reason);
  if (count == 0 || count == column_count) {
    return count;
  }
  serializer_internal_refuse_count(reason, row, count, column_count, "elements");
  return 0;
}

/**
 * Count the columns of a matrix. The first row says how many there are, and each other row has to
 * have as many.
 *
 * @param const struct json *array
 *   The array of the rows, with one element or more.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return size_t
 *   Their number. 0 when a row is refused.
 */
static size_t count_columns(const struct json *array, struct json_error *reason) {
  const struct json *first_row = json_first_child(array);

  // An array of numbers in one node has elements, but no nodes that could be rows.
  if (first_row == NULL) {
    serializer_internal_refuse(reason, JSON_WRONG_TYPE, 1, "this is no array");
    return 0;
  }
  size_t column_count = json_count(first_row);
  size_t row = 1;
  for (const struct json *node = first_row; node != NULL; node = json_next(node)) {
    if (count_row(node, row, column_count, reason) == 0) {
      return 0;
    }
    row++;
  }
  return column_count;
}

/**
 * Create a matrix from rows that have the same number of elements.
 *
 * @param const struct json *array
 *   The array of the rows.
 * @param size_t row_count
 *   The number of rows.
 * @param size_t column_count
 *   The number of elements in each of them.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return struct matrix*
 *   The matrix. NULL when an element is no finite number, or without memory.
 */
static struct matrix* read_rows(const struct json *array, size_t row_count, size_t column_count, struct json_error *reason) {
  struct matrix *matrix = matrix_create(row_count, column_count);
  if (matrix == NULL) {
    serializer_internal_refuse_without_memory(reason);
    return NULL;
  }
  const struct json *node = json_first_child(array);
  for (size_t row = 0; row < row_count; row++) {
    double *values = matrix_get_row(matrix, row);
    if (!serializer_internal_read_numbers(node, row + 1, values, reason)) {
      matrix_destroy(&matrix);
      return NULL;
    }
    node = json_next(node);
  }
  return matrix;
}

/**
 * Create a matrix from a JSON array.
 *
 * @param const struct json *array
 *   The array, or NULL.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return struct matrix*
 *   The matrix, or NULL.
 */
static struct matrix* read_matrix(const struct json *array, struct json_error *reason) {
  size_t row_count = serializer_internal_count_elements(array, 0, reason);
  if (row_count == 0) {
    return NULL;
  }
  size_t column_count = count_columns(array, reason);
  if (column_count == 0) {
    return NULL;
  }
  return read_rows(array, row_count, column_count, reason);
}

/** {@inheritdoc} */
struct matrix* matrix_from_json(const struct json *array, struct json_error *error) {
  struct json_error reason = {.status = JSON_OK};
  struct matrix *matrix = read_matrix(array, &reason);
  serializer_internal_give_reason(&reason, error);
  return matrix;
}

/**
 * Say which side of a matrix has the wrong length. When the rows are as many as they have to be, it
 * is the length of each row, so the reason names the first one.
 *
 * @param const struct matrix *matrix
 *   The matrix that was read.
 * @param const struct matrix *needed_matrix
 *   The matrix of the program, which has another size.
 * @param struct json_error *reason
 *   Receives the reason.
 */
static void refuse_size(const struct matrix *matrix, const struct matrix *needed_matrix, struct json_error *reason) {
  if (matrix->row_count != needed_matrix->row_count) {
    serializer_internal_refuse_count(reason, 0, matrix->row_count, needed_matrix->row_count, "rows");
    return;
  }
  serializer_internal_refuse_count(reason, 1, matrix->column_count, needed_matrix->column_count, "elements");
}

/**
 * Fill a matrix from a JSON array. The array becomes a matrix of its own first, so a mistake in
 * its last element changes nothing.
 *
 * @param const struct json *array
 *   The array, or NULL.
 * @param struct matrix *matrix_out
 *   The matrix, or NULL.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 */
static void fill_matrix(const struct json *array, struct matrix *matrix_out, struct json_error *reason) {
  if (!matrix_has_values(matrix_out)) {
    serializer_internal_refuse(reason, JSON_BAD_ARGUMENT, 0, "the matrix to fill has no values");
    return;
  }
  struct matrix *matrix = read_matrix(array, reason);
  if (matrix == NULL) {
    return;
  }
  if (matrix_copy_into(matrix, matrix_out) != MATRIX_OK) {
    refuse_size(matrix, matrix_out, reason);
  }
  matrix_destroy(&matrix);
}

/** {@inheritdoc} */
enum json_status matrix_read_json(const struct json *array, struct matrix *matrix_out, struct json_error *error) {
  struct json_error reason = {.status = JSON_OK};
  fill_matrix(array, matrix_out, &reason);
  serializer_internal_give_reason(&reason, error);
  return reason.status;
}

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
 * @file objects_unit_tests.c
 * @brief The tests with vectors and matrices that can't be written.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include <json_status_codes.h>
#include <json_text.h>
#include <json_tree.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "objects_unit_tests.h"

/**
 * Check that there is no array for a vector.
 *
 * @param const struct vector *vector
 *   The vector.
 * @param const char *name
 *   What is wrong with it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_vector(const struct vector *vector, const char *name) {
  struct json *array = vector_to_json(vector);
  size_t failure_count = unit_test_report("vector_to_json() refuses", name, array == NULL);
  json_destroy(&array);
  return failure_count;
}

/**
 * Check that there is no array for a matrix.
 *
 * @param const struct matrix *matrix
 *   The matrix.
 * @param const char *name
 *   What is wrong with it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_matrix(const struct matrix *matrix, const char *name) {
  struct json *array = matrix_to_json(matrix);
  size_t failure_count = unit_test_report("matrix_to_json() refuses", name, array == NULL);
  json_destroy(&array);
  return failure_count;
}

/**
 * Check every form of a vector and of a matrix that has no values.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_objects_without_values(void) {
  double values[] = {1.5, 2.5, 3.5, 4.5};
  size_t failure_count = check_refused_vector(NULL, "NULL");
  const struct vector zero_vector = {.count = 0};
  failure_count += check_refused_vector(&zero_vector, "a vector that was only set to 0");
  const struct vector hollow_vector = {.items = NULL, .count = 2};
  failure_count += check_refused_vector(&hollow_vector, "a vector without its array");
  const struct vector short_vector = {.items = values, .count = 0};
  failure_count += check_refused_vector(&short_vector, "a vector with a count of 0");
  const struct vector large_vector = {.items = values, .count = SIZE_MAX};
  failure_count += check_refused_vector(&large_vector, "a vector with more values than the memory can hold");

  failure_count += check_refused_matrix(NULL, "NULL");
  const struct matrix zero_matrix = {.row_count = 0};
  failure_count += check_refused_matrix(&zero_matrix, "a matrix that was only set to 0");
  const struct matrix hollow_matrix = {.items = NULL, .row_count = 2, .column_count = 2};
  failure_count += check_refused_matrix(&hollow_matrix, "a matrix without its array");
  const struct matrix flat_matrix = {.items = values, .row_count = 0, .column_count = 2};
  failure_count += check_refused_matrix(&flat_matrix, "a matrix without rows");
  const struct matrix narrow_matrix = {.items = values, .row_count = 2, .column_count = 0};
  failure_count += check_refused_matrix(&narrow_matrix, "a matrix without columns");
  const struct matrix large_matrix = {.items = values, .row_count = (SIZE_MAX / 2) + 1, .column_count = 2};
  failure_count += check_refused_matrix(&large_matrix, "a matrix whose number of values goes round to 0");
  return failure_count;
}

/**
 * Add an array to an object, and check that the object can't be written, and that the error names
 * the member.
 *
 * @param struct json *array
 *   The array, which the object takes over.
 * @param const char *name
 *   What is wrong with its numbers.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_text(struct json *array, const char *name) {
  size_t failure_count = unit_test_report("there is an array for", name, array != NULL);
  struct json *object = json_object();
  json_object_add(object, "weights", array);
  struct json_error error;
  char *text = json_encode(object, &error);
  failure_count += unit_test_report("json_encode() refuses", name, text == NULL && error.status == JSON_NOT_FINITE);
  bool has_name = (strstr(error.reason, "weights") != NULL);
  failure_count += unit_test_report("the error names the member for", name, has_name);
  allocator_free(text);
  json_destroy(&object);
  return failure_count;
}

/**
 * Check numbers that JSON doesn't have, at the beginning, in the middle and at the end.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers_without_a_text(void) {
  double first[] = {NAN, 2.0, 3.0, 4.0, 5.0, 6.0};
  double middle[] = {1.0, 2.0, 3.0, INFINITY, 5.0, 6.0};
  double last[] = {1.0, 2.0, 3.0, 4.0, 5.0, -INFINITY};
  const struct vector first_vector = {.items = first, .count = 6};
  struct json *first_array = vector_to_json(&first_vector);
  size_t failure_count = check_refused_text(first_array, "a vector with a NaN as the first number");
  const struct vector middle_vector = {.items = middle, .count = 6};
  struct json *middle_array = vector_to_json(&middle_vector);
  failure_count += check_refused_text(middle_array, "a vector with an infinity in the middle");
  const struct vector last_vector = {.items = last, .count = 6};
  struct json *last_array = vector_to_json(&last_vector);
  failure_count += check_refused_text(last_array, "a vector with a negative infinity as the last number");

  const struct matrix first_matrix = {.items = first, .row_count = 2, .column_count = 3};
  struct json *first_rows = matrix_to_json(&first_matrix);
  failure_count += check_refused_text(first_rows, "a matrix with a NaN as the first number");
  const struct matrix middle_matrix = {.items = middle, .row_count = 2, .column_count = 3};
  struct json *middle_rows = matrix_to_json(&middle_matrix);
  failure_count += check_refused_text(middle_rows, "a matrix with an infinity in the middle");
  const struct matrix last_matrix = {.items = last, .row_count = 2, .column_count = 3};
  struct json *last_rows = matrix_to_json(&last_matrix);
  failure_count += check_refused_text(last_rows, "a matrix with a negative infinity as the last number");
  return failure_count;
}

/** {@inheritdoc} */
size_t run_objects_unit_tests(void) {
  size_t failure_count = check_objects_without_values();
  failure_count += check_numbers_without_a_text();
  return failure_count;
}

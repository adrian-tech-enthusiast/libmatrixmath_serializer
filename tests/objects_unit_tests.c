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
#include <stddef.h>
#include <stdlib.h>
#include <allocator.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "json_texts.h"
#include "objects_unit_tests.h"

/**
 * Check that a vector gives neither a node nor a text.
 *
 * @param const struct vector *vector
 *   The vector, or NULL.
 * @param const char *name
 *   What is wrong with it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_vector(const struct vector *vector, const char *name) {
  struct json *array = vector_to_json(vector);
  int failure_count = unit_test_report("vector_to_json() refuses", array == NULL, name);
  json_destroy(array);
  char *text = write_vector_text(vector);
  failure_count += unit_test_report("json_encode() refuses the array of a vector", text == NULL, name);
  allocator_free(text);
  return failure_count;
}

/**
 * Check that a matrix gives neither a node nor a text.
 *
 * @param const struct matrix *matrix
 *   The matrix, or NULL.
 * @param const char *name
 *   What is wrong with it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_matrix(const struct matrix *matrix, const char *name) {
  struct json *array = matrix_to_json(matrix);
  int failure_count = unit_test_report("matrix_to_json() refuses", array == NULL, name);
  json_destroy(array);
  char *text = write_matrix_text(matrix);
  failure_count += unit_test_report("json_encode() refuses the array of a matrix", text == NULL, name);
  allocator_free(text);
  return failure_count;
}

/**
 * Check vectors and matrices that have no values. Their texts would be [] and [[],[]], which no
 * reader takes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_objects_without_values(void) {
  double values[] = {1.5, 2.5, 3.5, 4.5};
  int failure_count = check_vector(NULL, "NULL");
  const struct vector zero_vector = {.count = 0};
  failure_count += check_vector(&zero_vector, "a vector that was only set to 0");
  const struct vector hollow_vector = {.items = NULL, .count = 2};
  failure_count += check_vector(&hollow_vector, "a vector without its array");
  const struct vector short_vector = {.items = values, .count = 0};
  failure_count += check_vector(&short_vector, "a vector with a count of 0");
  const struct vector negative_vector = {.items = values, .count = -1};
  failure_count += check_vector(&negative_vector, "a vector with a count of -1");

  failure_count += check_matrix(NULL, "NULL");
  const struct matrix zero_matrix = {.rows = 0};
  failure_count += check_matrix(&zero_matrix, "a matrix that was only set to 0");
  const struct matrix hollow_matrix = {.items = NULL, .rows = 2, .columns = 2};
  failure_count += check_matrix(&hollow_matrix, "a matrix without its array");
  const struct matrix flat_matrix = {.items = values, .rows = 0, .columns = 2};
  failure_count += check_matrix(&flat_matrix, "a matrix without rows");
  const struct matrix narrow_matrix = {.items = values, .rows = 2, .columns = 0};
  failure_count += check_matrix(&narrow_matrix, "a matrix without columns");
  const struct matrix negative_matrix = {.items = values, .rows = -2, .columns = -2};
  failure_count += check_matrix(&negative_matrix, "a matrix with -2 rows and -2 columns");
  const struct matrix large_matrix = {.items = values, .rows = 65536, .columns = 65536};
  failure_count += check_matrix(&large_matrix, "a matrix with more values than an int can count");
  return failure_count;
}

/**
 * Check numbers that JSON doesn't have, at the first, a middle and the last place.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_numbers_without_a_text(void) {
  double first[] = {NAN, 2.0, 3.0, 4.0, 5.0, 6.0};
  double middle[] = {1.0, 2.0, 3.0, INFINITY, 5.0, 6.0};
  double last[] = {1.0, 2.0, 3.0, 4.0, 5.0, -INFINITY};
  const struct vector first_vector = {.items = first, .count = 6};
  int failure_count = check_vector(&first_vector, "a NaN as the first number");
  const struct vector middle_vector = {.items = middle, .count = 6};
  failure_count += check_vector(&middle_vector, "an infinity in the middle");
  const struct vector last_vector = {.items = last, .count = 6};
  failure_count += check_vector(&last_vector, "a negative infinity as the last number");

  const struct matrix first_matrix = {.items = first, .rows = 2, .columns = 3};
  failure_count += check_matrix(&first_matrix, "a NaN as the first number");
  const struct matrix middle_matrix = {.items = middle, .rows = 2, .columns = 3};
  failure_count += check_matrix(&middle_matrix, "an infinity in the middle");
  const struct matrix last_matrix = {.items = last, .rows = 2, .columns = 3};
  failure_count += check_matrix(&last_matrix, "a negative infinity as the last number");
  return failure_count;
}

/** {@inheritdoc} */
int run_objects_unit_tests(void) {
  int failure_count = check_objects_without_values();
  failure_count += check_numbers_without_a_text();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

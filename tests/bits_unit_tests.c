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
 * @file bits_unit_tests.c
 * @brief The tests that compare the bits of numbers before and after.
 */

#include <float.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <json_tree.h>
#include <matrixmath.h>
#include <num.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "bits_unit_tests.h"
#include "json_texts.h"

/**
 * The shape of the matrix, and the number of values in it. That is more than the factor below
 * needs from the smallest double to the largest one.
 */
#define ROW_COUNT 50
#define COLUMN_COUNT 48
#define VALUE_COUNT (ROW_COUNT * COLUMN_COUNT)

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * The step from one number to the next one. It is less than 2, so there are numbers for each
 * exponent, and the digits differ from one to the next.
 */
static const double factor = 1.9;

/**
 * Compare a vector with the values that it was made of, and destroy it.
 *
 * @param const char *name
 *   What the values are.
 * @param const char *way
 *   Which way they took.
 * @param struct vector *vector
 *   The vector, or NULL.
 * @param const double *values
 *   The values.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_vector(const char *name, const char *way, struct vector *vector, const double *values) {
  char check_name[NAME_SIZE];
  (void)snprintf(check_name, sizeof(check_name), "%s: the vector %s", name, way); // The room is enough for each name.
  bool is_vector = vector != NULL && vector->count == VALUE_COUNT;
  size_t failure_count = unit_test_report(check_name, "has all of them", is_vector);
  if (is_vector) {
    failure_count += unit_test_identical(check_name, vector->items, values, VALUE_COUNT);
  }
  vector_destroy(&vector);
  return failure_count;
}

/**
 * Compare a matrix with the values that it was made of, and destroy it.
 *
 * @param const char *name
 *   What the values are.
 * @param const char *way
 *   Which way they took.
 * @param struct matrix *matrix
 *   The matrix, or NULL.
 * @param const double *values
 *   The values.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_matrix(const char *name, const char *way, struct matrix *matrix, const double *values) {
  char check_name[NAME_SIZE];
  (void)snprintf(check_name, sizeof(check_name), "%s: the matrix %s", name, way); // The room is enough for each name.
  bool is_matrix = matrix != NULL && matrix->row_count == ROW_COUNT && matrix->column_count == COLUMN_COUNT;
  size_t failure_count = unit_test_report(check_name, "has all of them", is_matrix);
  if (is_matrix) {
    failure_count += unit_test_identical(check_name, matrix->items, values, VALUE_COUNT);
  }
  matrix_destroy(&matrix);
  return failure_count;
}

/**
 * Write a vector and a matrix with the same values, read both, and compare the bits. Each goes two
 * ways: through a text, and from one node to the other, as in a tree that is never written.
 *
 * @param const char *name
 *   What the values are.
 * @param double *values
 *   The values, one for each place of the matrix. They stay as they are.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_bits(const char *name, double *values) {
  const struct vector vector = {.items = values, .count = VALUE_COUNT};
  char *vector_text = write_vector_text(&vector, NULL);
  struct vector *text_vector = read_vector_text(vector_text, NULL);
  size_t failure_count = check_vector(name, "from a text", text_vector, values);
  allocator_free(vector_text);
  struct json *numbers = vector_to_json(&vector);
  struct vector *node_vector = vector_from_json(numbers, NULL);
  failure_count += check_vector(name, "from a node", node_vector, values);
  json_destroy(&numbers);

  const struct matrix matrix = {.items = values, .row_count = ROW_COUNT, .column_count = COLUMN_COUNT};
  char *matrix_text = write_matrix_text(&matrix, NULL);
  struct matrix *text_matrix = read_matrix_text(matrix_text, NULL);
  failure_count += check_matrix(name, "from a text", text_matrix, values);
  allocator_free(matrix_text);
  struct json *rows = matrix_to_json(&matrix);
  struct matrix *node_matrix = matrix_from_json(rows, NULL);
  failure_count += check_matrix(name, "from nodes", node_matrix, values);
  json_destroy(&rows);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_bits_unit_tests(void) {
  static double values[VALUE_COUNT] = {0.1, 1.0 / 3.0, 1e-14, 1e300, DBL_MIN, DBL_TRUE_MIN, DBL_MAX, -DBL_MAX, 0.0, -0.0, 9007199254740992.0, 320.2519111111193};
  size_t failure_count = check_bits("the numbers at the limits", values);

  // From the smallest double to the largest one, with a sign for every second number.
  double size = DBL_TRUE_MIN;
  size_t count = 0;
  while (num_is_finite(size) && count < VALUE_COUNT) {
    values[count] = (count % 2 == 0) ? size : -size;
    size *= factor;
    count++;
  }
  bool is_finite = num_is_finite(size);
  failure_count += unit_test_report("the numbers of every size", "reach the largest double", !is_finite);
  failure_count += check_bits("the numbers of every size", values);
  return failure_count;
}

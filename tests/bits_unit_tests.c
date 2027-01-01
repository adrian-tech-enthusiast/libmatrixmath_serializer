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
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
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
 * Write a vector and a matrix with the same values, read both, and compare the bits.
 *
 * @param const char *name
 *   What the values are.
 * @param double *values
 *   The values, one for each place of the matrix. They stay as they are.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_bits(const char *name, double *values) {
  char bits_name[NAME_SIZE];
  const struct vector vector = {.items = values, .count = VALUE_COUNT};
  char *vector_text = write_vector_text(&vector);
  struct vector *vector_copy = read_vector_text(vector_text);
  int is_vector = vector_copy != NULL && vector_copy->count == VALUE_COUNT;
  int failure_count = unit_test_report("a vector of all of them", is_vector, name);
  if (is_vector != 0) {
    (void)snprintf(bits_name, sizeof(bits_name), "%s: the vector", name); // Each name fits, here and below.
    failure_count += unit_test_identical(bits_name, vector_copy->items, values, VALUE_COUNT);
  }
  vector_destroy(vector_copy);
  allocator_free(vector_text);

  const struct matrix matrix = {.items = values, .rows = ROW_COUNT, .columns = COLUMN_COUNT};
  char *matrix_text = write_matrix_text(&matrix);
  struct matrix *matrix_copy = read_matrix_text(matrix_text);
  int is_matrix = matrix_copy != NULL && matrix_copy->rows == ROW_COUNT && matrix_copy->columns == COLUMN_COUNT;
  failure_count += unit_test_report("a matrix of all of them", is_matrix, name);
  if (is_matrix != 0) {
    (void)snprintf(bits_name, sizeof(bits_name), "%s: the matrix", name);
    failure_count += unit_test_identical(bits_name, matrix_copy->items, values, VALUE_COUNT);
  }
  matrix_destroy(matrix_copy);
  allocator_free(matrix_text);
  return failure_count;
}

/** {@inheritdoc} */
int run_bits_unit_tests(void) {
  static double values[VALUE_COUNT] = {0.1, 1.0 / 3.0, 1e-14, 1e300, DBL_MIN, DBL_TRUE_MIN, DBL_MAX, -DBL_MAX, 0.0, -0.0, 9007199254740992.0, 320.2519111111193};
  int failure_count = check_bits("the numbers at the limits", values);

  // From the smallest double to the largest one, with a sign for every second number.
  double size = DBL_TRUE_MIN;
  int count = 0;
  while (isfinite(size) && count < VALUE_COUNT) {
    values[count] = (count % 2 == 0) ? size : -size;
    size *= factor;
    count++;
  }
  int is_finite = isfinite(size);
  failure_count += unit_test_report("the numbers of every size", is_finite == 0, "reach the largest double");
  failure_count += check_bits("the numbers of every size", values);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

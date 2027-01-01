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
 * @file old_files_unit_tests.c
 * @brief The tests of texts that earlier versions wrote.
 *
 * Each text stands here as the released version wrote it, and each number with its bits, as a
 * hexadecimal one.
 */

#include <stdbool.h>
#include <stddef.h>
#include <json_status_codes.h>
#include <matrixmath.h>
#include <test.h>
#include "json_texts.h"
#include "old_files_unit_tests.h"

/**
 * The size of the matrix that version 4.1.0 wrote.
 */
#define ROW_COUNT 3
#define COLUMN_COUNT 4
#define VALUE_COUNT (ROW_COUNT * COLUMN_COUNT)

/**
 * Its numbers.
 */
static const double numbers[VALUE_COUNT] = {
  0x1.999999999999ap-4, 0x1.5555555555555p-2, -0x1.6849b86a12b9bp-47, 0x1.7e43c8800759cp+996, 0x1p-1022, 0x0.0000000000001p-1022,
  0x1.fffffffffffffp+1023, -0x0p+0, 0x1p+53, 0x1.40407d3f1fc1ap+8, -0x1.0c6f7a0b5ed8dp-22, 0x1.78c29dcp+23,
};

/**
 * What version 4.1.0 wrote for them, as a vector and as a matrix. Each number has up to 17 digits.
 */
static const char vector_text[] = "[0.10000000000000001,0.33333333333333331,-1e-14,1.0000000000000001e+300,2.2250738585072014e-308,4.9406564584124654e-324,1.7976931348623157e+308,-0,9007199254740992,320.25191111111928,-2.4999999999999999e-07,12345678.875]";
static const char matrix_text[] = "[[0.10000000000000001,0.33333333333333331,-1e-14,1.0000000000000001e+300],[2.2250738585072014e-308,4.9406564584124654e-324,1.7976931348623157e+308,-0],[9007199254740992,320.25191111111928,-2.4999999999999999e-07,12345678.875]]";

/**
 * A matrix in the form of version 1: each number is a string with 13 decimals.
 */
static const char string_text[] = "[[\"0.3333333333333\",\"-2.5000000000000\"],[\"0.0000000000000\",\"320.2519111111193\"]]";

/**
 * What its strings say, as version 4.1.0 read them.
 */
static const double string_numbers[4] = {0x1.55555555552fdp-2, -0x1.4p+1, 0x0p+0, 0x1.40407d3f1fc1ap+8};

/** {@inheritdoc} */
size_t run_old_files_unit_tests(void) {
  struct json_error error;
  struct vector *vector = read_vector_text(vector_text, &error);
  bool is_vector = vector != NULL && vector->count == VALUE_COUNT;
  size_t failure_count = unit_test_report("the vector of version 4.1.0", "is read", is_vector);
  if (is_vector) {
    failure_count += unit_test_identical("the vector of version 4.1.0", vector->items, numbers, VALUE_COUNT);
  }
  vector_destroy(&vector);

  struct matrix *matrix = read_matrix_text(matrix_text, &error);
  bool is_matrix = matrix != NULL && matrix->row_count == ROW_COUNT && matrix->column_count == COLUMN_COUNT;
  failure_count += unit_test_report("the matrix of version 4.1.0", "is read", is_matrix);
  if (is_matrix) {
    failure_count += unit_test_identical("the matrix of version 4.1.0", matrix->items, numbers, VALUE_COUNT);
  }
  matrix_destroy(&matrix);

  matrix = read_matrix_text(string_text, &error);
  is_matrix = matrix != NULL && matrix->row_count == 2 && matrix->column_count == 2;
  failure_count += unit_test_report("the matrix of version 1", "is read", is_matrix);
  if (is_matrix) {
    failure_count += unit_test_identical("the matrix of version 1", matrix->items, string_numbers, 4);
  }
  matrix_destroy(&matrix);
  return failure_count;
}

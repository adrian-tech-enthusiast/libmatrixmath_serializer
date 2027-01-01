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
 * @file filled_objects_unit_tests.c
 * @brief The tests of the functions that fill a vector or a matrix of the program.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <json_status_codes.h>
#include <json_text.h>
#include <json_tree.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "filled_objects_unit_tests.h"

/**
 * The size of the matrix, and of the vector, which has as many values.
 */
#define ROW_COUNT 2
#define COLUMN_COUNT 3
#define VALUE_COUNT (ROW_COUNT * COLUMN_COUNT)

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * What stands in the objects before each call.
 */
static const double old_values[VALUE_COUNT] = {7.25, -0.0, 1e300, 0.7, -12.5, 3.0};

/**
 * What the good texts say. None of them but the last is a sum of a few powers of 2, so a place that
 * is less exact than a double changes them.
 */
static const double new_values[VALUE_COUNT] = {0.1, -0.3, 320.2519111111193, 1e-14, 0.7, 6.0};

/**
 * A text, and what has to come of it.
 */
struct fill_case {

  /**
   * What is special about it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text. NULL for a call without an array.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The status.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The sentence.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * The cases for a vector of 6 values.
 */
static const struct fill_case vector_cases[] = {
  {"an array of the same size", "[0.1,-0.3,320.2519111111193,1e-14,0.7,6]", JSON_OK, ""},
  {"no array", NULL, JSON_BAD_ARGUMENT, "there is no array"},
  {"a text in place of an array", "\"1\"", JSON_WRONG_TYPE, "this is no array"},
  {"an empty array", "[]", JSON_TOO_SMALL, "there are no elements"},
  {"an array that is one shorter", "[1,2,3,4,5]", JSON_TOO_SMALL, "the number of elements is 5, and 6 is needed"},
  {"an array that is one longer", "[1,2,3,4,5,6,7]", JSON_TOO_LARGE, "the number of elements is 7, and 6 is needed"},
  {"a mistake in the last element", "[1,2,3,4,5,null]", JSON_WRONG_TYPE, "element 6 is no finite number"},
};

/**
 * The cases for a matrix of 2 rows and 3 columns.
 */
static const struct fill_case matrix_cases[] = {
  {"rows of the same size", "[[0.1,-0.3,320.2519111111193],[1e-14,0.7,6]]", JSON_OK, ""},
  {"no array", NULL, JSON_BAD_ARGUMENT, "there is no array"},
  {"a text in place of an array", "\"1\"", JSON_WRONG_TYPE, "this is no array"},
  {"an empty array", "[]", JSON_TOO_SMALL, "there are no elements"},
  {"one row less", "[[1,2,3]]", JSON_TOO_SMALL, "the number of rows is 1, and 2 is needed"},
  {"one row more", "[[1,2,3],[4,5,6],[7,8,9]]", JSON_TOO_LARGE, "the number of rows is 3, and 2 is needed"},
  {"one column less", "[[1,2],[3,4]]", JSON_TOO_SMALL, "row 1: the number of elements is 2, and 3 is needed"},
  {"one column more", "[[1,2,3,4],[5,6,7,8]]", JSON_TOO_LARGE, "row 1: the number of elements is 4, and 3 is needed"},
  {"as many values in 3 rows of 2", "[[1,2],[3,4],[5,6]]", JSON_TOO_LARGE, "the number of rows is 3, and 2 is needed"},
  {"a last row that is one shorter", "[[1,2,3],[4,5]]", JSON_TOO_SMALL, "row 2: the number of elements is 2, and 3 is needed"},
  {"a last row that is one longer", "[[1,2,3],[4,5,6,7]]", JSON_TOO_LARGE, "row 2: the number of elements is 4, and 3 is needed"},
  {"a mistake in the last element of the last row", "[[1,2,3],[4,5,\"x\"]]", JSON_WRONG_TYPE, "row 2: element 3 is no finite number"},
};

/**
 * Check what a call answered, and the numbers that it left behind.
 *
 * @param const struct fill_case *test
 *   The case.
 * @param enum json_status status
 *   The answer.
 * @param const struct json_error *error
 *   The error, which has to say the same.
 * @param const double *values
 *   The numbers of the object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_answer(const struct fill_case *test, enum json_status status, const struct json_error *error, const double *values) {
  size_t failure_count = unit_test_report(test->name, "gives the right status", status == test->status);
  failure_count += unit_test_report(test->name, "gives the same status in the error", error->status == status);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: the sentence", test->name); // Each name fits, here and below.
  failure_count += unit_test_text(name, error->reason, test->reason);
  (void)snprintf(name, sizeof(name), "%s: the values", test->name);
  const double *expected = (test->status == JSON_OK) ? new_values : old_values;
  return failure_count + unit_test_identical(name, values, expected, VALUE_COUNT);
}

/**
 * Fill a vector from an array.
 *
 * @param const struct fill_case *test
 *   The case. Its text isn't read here.
 * @param const struct json *array
 *   The array, or NULL.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_vector(const struct fill_case *test, const struct json *array) {
  double values[VALUE_COUNT];
  memcpy(values, old_values, sizeof(values));
  struct vector vector = {.items = values, .count = VALUE_COUNT};
  struct json_error error = {.status = JSON_NO_MEMORY, .reason = "an old reason"};
  enum json_status status = vector_read_json(array, &vector, &error);
  unit_test_begin_case("vector_read_json()");
  size_t failure_count = check_answer(test, status, &error, values);
  unit_test_end_case();
  return failure_count;
}

/**
 * Fill a matrix from an array.
 *
 * @param const struct fill_case *test
 *   The case. Its text isn't read here.
 * @param const struct json *array
 *   The array, or NULL.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_matrix(const struct fill_case *test, const struct json *array) {
  double values[VALUE_COUNT];
  memcpy(values, old_values, sizeof(values));
  struct matrix matrix = {.items = values, .row_count = ROW_COUNT, .column_count = COLUMN_COUNT};
  struct json_error error = {.status = JSON_NO_MEMORY, .reason = "an old reason"};
  enum json_status status = matrix_read_json(array, &matrix, &error);
  unit_test_begin_case("matrix_read_json()");
  size_t failure_count = check_answer(test, status, &error, values);
  unit_test_end_case();
  return failure_count;
}

/**
 * Fill a vector and a matrix from each text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(vector_cases) / sizeof(vector_cases[0]); i++) {
    struct json *array = json_decode(vector_cases[i].text, NULL);
    failure_count += check_vector(&vector_cases[i], array);
    json_destroy(&array);
  }
  for (size_t i = 0; i < sizeof(matrix_cases) / sizeof(matrix_cases[0]); i++) {
    struct json *array = json_decode(matrix_cases[i].text, NULL);
    failure_count += check_matrix(&matrix_cases[i], array);
    json_destroy(&array);
  }
  return failure_count;
}

/**
 * Fill a vector and a matrix from arrays that were never a text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_trees(void) {
  static const struct fill_case good_case = {"an array of the program", NULL, JSON_OK, ""};
  struct json *numbers = json_numbers(new_values, VALUE_COUNT);
  size_t failure_count = check_vector(&good_case, numbers);
  json_destroy(&numbers);

  // The last number of the last row is the wrong one.
  double wrong_values[VALUE_COUNT];
  memcpy(wrong_values, new_values, sizeof(wrong_values));
  wrong_values[VALUE_COUNT - 1] = NAN;
  const struct vector wrong_vector = {.items = wrong_values, .count = VALUE_COUNT};
  struct json *wrong_numbers = vector_to_json(&wrong_vector);
  static const struct fill_case vector_case = {"an array of the program with a NaN at its end", NULL, JSON_NOT_FINITE, "element 6 is no finite number"};
  failure_count += check_vector(&vector_case, wrong_numbers);
  json_destroy(&wrong_numbers);
  const struct matrix wrong_matrix = {.items = wrong_values, .row_count = ROW_COUNT, .column_count = COLUMN_COUNT};
  struct json *wrong_rows = matrix_to_json(&wrong_matrix);
  static const struct fill_case matrix_case = {"rows of the program with a NaN at their end", NULL, JSON_NOT_FINITE, "row 2: element 3 is no finite number"};
  failure_count += check_matrix(&matrix_case, wrong_rows);
  json_destroy(&wrong_rows);
  return failure_count;
}

/**
 * Check that an answer refuses the object of the program.
 *
 * @param const char *name
 *   What is wrong with the object.
 * @param enum json_status status
 *   The answer.
 * @param const struct json_error *error
 *   The error.
 * @param const char *reason
 *   The right sentence.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_object(const char *name, enum json_status status, const struct json_error *error, const char *reason) {
  size_t failure_count = unit_test_report(name, "can't be filled", status == JSON_BAD_ARGUMENT && error->status == status);
  return failure_count + unit_test_text(name, error->reason, reason);
}

/**
 * Fill objects that have no values, from good arrays.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_objects_without_values(void) {
  static const char vector_reason[] = "the vector to fill has no values";
  static const char matrix_reason[] = "the matrix to fill has no values";
  struct json_error error;
  struct json *numbers = json_numbers(new_values, VALUE_COUNT);
  enum json_status status = vector_read_json(numbers, NULL, &error);
  size_t failure_count = check_refused_object("a vector that is NULL", status, &error, vector_reason);
  struct vector zero_vector = {.count = 0};
  status = vector_read_json(numbers, &zero_vector, &error);
  failure_count += check_refused_object("a vector that was only set to 0", status, &error, vector_reason);
  struct vector hollow_vector = {.items = NULL, .count = VALUE_COUNT};
  status = vector_read_json(numbers, &hollow_vector, &error);
  failure_count += check_refused_object("a vector without its array", status, &error, vector_reason);
  double values[VALUE_COUNT];
  memcpy(values, old_values, sizeof(values));
  struct vector large_vector = {.items = values, .count = SIZE_MAX};
  status = vector_read_json(numbers, &large_vector, &error);
  failure_count += check_refused_object("a vector with more values than the memory can hold", status, &error, vector_reason);
  status = vector_read_json(numbers, NULL, NULL);
  failure_count += unit_test_report("vector_read_json()", "takes a program without an error", status == JSON_BAD_ARGUMENT);
  json_destroy(&numbers);

  const struct matrix good_matrix = {.items = values, .row_count = ROW_COUNT, .column_count = COLUMN_COUNT};
  struct json *rows = matrix_to_json(&good_matrix);
  status = matrix_read_json(rows, NULL, &error);
  failure_count += check_refused_object("a matrix that is NULL", status, &error, matrix_reason);
  struct matrix zero_matrix = {.row_count = 0};
  status = matrix_read_json(rows, &zero_matrix, &error);
  failure_count += check_refused_object("a matrix that was only set to 0", status, &error, matrix_reason);
  struct matrix hollow_matrix = {.items = NULL, .row_count = ROW_COUNT, .column_count = COLUMN_COUNT};
  status = matrix_read_json(rows, &hollow_matrix, &error);
  failure_count += check_refused_object("a matrix without its array", status, &error, matrix_reason);
  struct matrix large_matrix = {.items = values, .row_count = (SIZE_MAX / 2) + 1, .column_count = 2};
  status = matrix_read_json(rows, &large_matrix, &error);
  failure_count += check_refused_object("a matrix whose number of values goes round to 0", status, &error, matrix_reason);
  status = matrix_read_json(rows, NULL, NULL);
  failure_count += unit_test_report("matrix_read_json()", "takes a program without an error", status == JSON_BAD_ARGUMENT);
  json_destroy(&rows);
  return failure_count + unit_test_identical("the values beside the refused objects", values, old_values, VALUE_COUNT);
}

/** {@inheritdoc} */
size_t run_filled_objects_unit_tests(void) {
  size_t failure_count = check_texts();
  failure_count += check_trees();
  failure_count += check_objects_without_values();
  return failure_count;
}

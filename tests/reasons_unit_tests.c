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
 * @file reasons_unit_tests.c
 * @brief The tests of the reasons for a refusal.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <json_status_codes.h>
#include <json_tree.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "json_texts.h"
#include "reasons_unit_tests.h"

/**
 * A text that is refused, and what the error has to say.
 */
struct reason_case {

  /**
   * The text.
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
 * Texts that are no vector.
 */
static const struct reason_case vector_cases[] = {
  {"7", JSON_WRONG_TYPE, "this is no array"},
  {"null", JSON_WRONG_TYPE, "this is no array"},
  {"{\"a\":1}", JSON_WRONG_TYPE, "this is no array"},
  {"[]", JSON_TOO_SMALL, "there are no elements"},
  {"[null,1]", JSON_WRONG_TYPE, "element 1 is no finite number"},
  {"[1,2,\"abc\"]", JSON_WRONG_TYPE, "element 3 is no finite number"},
  {"[1,[2],3]", JSON_WRONG_TYPE, "element 2 is no finite number"},
  {"[1,\"-1e999\"]", JSON_WRONG_TYPE, "element 2 is no finite number"},
};

/**
 * Texts that are no matrix.
 */
static const struct reason_case matrix_cases[] = {
  {"7", JSON_WRONG_TYPE, "this is no array"},
  {"[]", JSON_TOO_SMALL, "there are no elements"},
  {"[1,2]", JSON_WRONG_TYPE, "row 1: this is no array"},
  {"[{\"a\":1}]", JSON_WRONG_TYPE, "row 1: this is no array"},
  {"[[]]", JSON_TOO_SMALL, "row 1: there are no elements"},
  {"[[1,2],[3,4],5]", JSON_WRONG_TYPE, "row 3: this is no array"},
  {"[[1,2],[]]", JSON_TOO_SMALL, "row 2: there are no elements"},
  {"[[1,2],[3]]", JSON_TOO_SMALL, "row 2: the number of elements is 1, and 2 is needed"},
  {"[[1,2],[3,4],[5,6,7]]", JSON_TOO_LARGE, "row 3: the number of elements is 3, and 2 is needed"},
  {"[[1,2],[3,null]]", JSON_WRONG_TYPE, "row 2: element 2 is no finite number"},
  {"[[\"1e999\",2],[3,4]]", JSON_WRONG_TYPE, "row 1: element 1 is no finite number"},
};

/**
 * Tell whether an error names no place in a text and no error of the system. Only json_decode() and
 * the functions for files know these.
 *
 * @param const struct json_error *error
 *   The error.
 *
 * @return bool
 *   True when it names none.
 */
static bool is_without_place(const struct json_error *error) {
  return error->line == 0 && error->column == 0 && error->system_error == 0;
}

/**
 * Compare an error with what it has to say.
 *
 * @param const char *name
 *   What was read.
 * @param const struct json_error *error
 *   The error.
 * @param enum json_status status
 *   The right status.
 * @param const char *reason
 *   The right sentence.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_error(const char *name, const struct json_error *error, enum json_status status, const char *reason) {
  bool has_status = error->status == status && is_without_place(error);
  size_t failure_count = unit_test_report(name, "gives the right status, and no place in a text", has_status);
  return failure_count + unit_test_text(name, error->reason, reason);
}

/**
 * Read each text, and compare the reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(vector_cases) / sizeof(vector_cases[0]); i++) {
    const struct reason_case *test = &vector_cases[i];
    struct json_error error;
    struct vector *vector = read_vector_text(test->text, &error);
    unit_test_begin_case("a vector");
    failure_count += check_error(test->text, &error, test->status, test->reason);
    unit_test_end_case();
    vector_destroy(&vector);
  }
  for (size_t i = 0; i < sizeof(matrix_cases) / sizeof(matrix_cases[0]); i++) {
    const struct reason_case *test = &matrix_cases[i];
    struct json_error error;
    struct matrix *matrix = read_matrix_text(test->text, &error);
    unit_test_begin_case("a matrix");
    failure_count += check_error(test->text, &error, test->status, test->reason);
    unit_test_end_case();
    matrix_destroy(&matrix);
  }
  return failure_count;
}

/**
 * Read arrays that a program built, and that no text can have.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_trees(void) {
  const double numbers[] = {1.0, 2.0, NAN};
  struct json *list = json_numbers(numbers, 3);
  struct json_error error;
  struct vector *vector = vector_from_json(list, &error);
  size_t failure_count = unit_test_report("numbers in one node with a NaN", "are no vector", vector == NULL);
  vector_destroy(&vector);
  failure_count += check_error("numbers in one node with a NaN", &error, JSON_NOT_FINITE, "element 3 is no finite number");
  struct matrix *matrix = matrix_from_json(list, &error);
  failure_count += unit_test_report("numbers in one node", "are no matrix", matrix == NULL);
  matrix_destroy(&matrix);
  failure_count += check_error("numbers in one node", &error, JSON_WRONG_TYPE, "row 1: this is no array");
  json_destroy(&list);

  // The rows of a matrix, which a program reads as a vector by mistake.
  struct json *rows = json_array();
  struct json *row = json_numbers(numbers, 2);
  json_array_add(rows, row);
  vector = vector_from_json(rows, &error);
  failure_count += unit_test_report("an array of rows", "is no vector", vector == NULL);
  vector_destroy(&vector);
  failure_count += check_error("an array of rows", &error, JSON_WRONG_TYPE, "element 1 is no finite number");
  json_destroy(&rows);

  struct json *empty_list = json_numbers(NULL, 0);
  vector = vector_from_json(empty_list, &error);
  failure_count += unit_test_report("one node without numbers", "is no vector", vector == NULL);
  vector_destroy(&vector);
  failure_count += check_error("one node without numbers", &error, JSON_TOO_SMALL, "there are no elements");
  json_destroy(&empty_list);

  struct json *array = json_array();
  struct json *node = json_number(-INFINITY);
  json_array_add(array, node);
  vector = vector_from_json(array, &error);
  failure_count += unit_test_report("a node with an infinity", "is no vector", vector == NULL);
  vector_destroy(&vector);
  failure_count += check_error("a node with an infinity", &error, JSON_NOT_FINITE, "element 1 is no finite number");
  json_destroy(&array);
  return failure_count;
}

/**
 * Read a good array into an error that has an old reason, and read without an error.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_good_arrays(void) {
  const double numbers[] = {1.5, 2.5};
  struct json *list = json_numbers(numbers, 2);
  struct json_error error = {.status = JSON_NO_MEMORY, .line = 1, .column = 2, .system_error = 3, .reason = "an old reason"};
  struct vector *vector = vector_from_json(list, &error);
  size_t failure_count = unit_test_report("a good array", "is a vector", vector != NULL);
  failure_count += check_error("a good array", &error, JSON_OK, "");
  vector_destroy(&vector);
  json_destroy(&list);

  vector = vector_from_json(NULL, NULL);
  failure_count += unit_test_report("vector_from_json()", "takes a program without an error", vector == NULL);
  vector_destroy(&vector);
  struct matrix *matrix = matrix_from_json(NULL, NULL);
  failure_count += unit_test_report("matrix_from_json()", "takes a program without an error", matrix == NULL);
  matrix_destroy(&matrix);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_reasons_unit_tests(void) {
  size_t failure_count = check_texts();
  failure_count += check_trees();
  failure_count += check_good_arrays();
  return failure_count;
}

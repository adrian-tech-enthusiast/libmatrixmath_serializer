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
 * @file damage_unit_tests.c
 * @brief The tests that change, cut and lengthen a text byte by byte.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <str_copy.h>
#include <test.h>
#include <test_damaged_texts.h>
#include "damage_unit_tests.h"
#include "json_texts.h"

/**
 * Read a text, and write what it says.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return char*
 *   A text, or NULL.
 */
typedef char* (*rewrite_function)(const char *text);

/**
 * What the reader of the copies needs.
 */
struct damage_test {

  /**
   * The function under test.
   *
   * @var rewrite_function rewrite.
   */
  rewrite_function rewrite;

  /**
   * How many copies it took so far. The text as it is comes last, and counts too.
   *
   * @var size_t taken_count.
   */
  size_t taken_count;
};

/**
 * Read a vector, and write it again.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return char*
 *   The new text, or NULL.
 */
static char* rewrite_vector(const char *text) {
  struct vector *vector = read_vector_text(text, NULL);
  char *new_text = write_vector_text(vector, NULL);
  vector_destroy(&vector);
  return new_text;
}

/**
 * Read a matrix, and write it again.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return char*
 *   The new text, or NULL.
 */
static char* rewrite_matrix(const char *text) {
  struct matrix *matrix = read_matrix_text(text, NULL);
  char *new_text = write_matrix_text(matrix, NULL);
  matrix_destroy(&matrix);
  return new_text;
}

/**
 * Take one damaged copy. When it is read at all, what is written stays the same the next time.
 *
 * @param const char *text
 *   The copy, without a closing zero byte.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   The struct damage_test.
 *
 * @return bool
 *   True when the copy is refused, or comes back the same; otherwise false.
 */
static bool read_copy(const char *text, size_t length, void *context) {
  struct damage_test *test = context;
  char *copy = str_copy_characters(text, length);
  char *first_text = test->rewrite(copy);
  char *second_text = test->rewrite(first_text);
  bool is_same = first_text == NULL || (second_text != NULL && strcmp(first_text, second_text) == 0);
  test->taken_count += (first_text != NULL);
  allocator_free(second_text);
  allocator_free(first_text);
  allocator_free(copy);
  return is_same;
}

/**
 * Give a reader every damaged copy of a text. How many of them are still right is up to libtest,
 * which makes them, so the number is only printed.
 *
 * @param const char *name
 *   What the text is.
 * @param const char *text
 *   The text.
 * @param rewrite_function rewrite
 *   The function under test.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_copies(const char *name, const char *text, rewrite_function rewrite) {
  struct damage_test test = {.rewrite = rewrite, .taken_count = 0};
  size_t length = strlen(text);
  size_t failure_count = unit_test_damaged_texts(name, text, length, read_copy, &test);
  printf("%s: %zu are taken.\n", name, test.taken_count);
  return failure_count + unit_test_report(name, "at least the text itself is taken", test.taken_count > 0);
}

/** {@inheritdoc} */
size_t run_damage_unit_tests(void) {
  size_t failure_count = check_copies("damaged copies of a vector", "[\"1.5\",\"-2.5\",\"0.25\",\"1e308\"]", rewrite_vector);
  failure_count += check_copies("damaged copies of a matrix", "[[-1.5,0.25,2.5],[-3.5,4.5,1e308]]", rewrite_matrix);
  return failure_count;
}

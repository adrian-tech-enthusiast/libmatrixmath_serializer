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
 * @file texts_unit_tests.c
 * @brief The tests that read texts, and write again what they got.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <json_status_codes.h>
#include <matrixmath.h>
#include <test.h>
#include <test_surroundings.h>
#include "json_texts.h"
#include "texts_unit_tests.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * A text, and what the library makes of it. Both readers get each text.
 */
struct text_case {

  /**
   * What the text shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How the library writes the vector that it read; NULL when the text is no vector.
   *
   * @var const char *vector.
   */
  const char *vector;

  /**
   * How the library writes the matrix that it read; NULL when the text is no matrix.
   *
   * @var const char *matrix.
   */
  const char *matrix;
};

/**
 * The texts.
 */
static const struct text_case text_cases[] = {
  /**
   * A vector.
   */
  {.name = "three numbers", .text = "[1.5,-0.25,2]", .vector = "[1.5,-0.25,2]"},
  {.name = "one number", .text = "[7]", .vector = "[7]"},
  {.name = "white space and exponents", .text = " [ 1e3 ,\n\t2.5E-1 ]\r\n", .vector = "[1000,0.25]"},
  {.name = "strings, as version 1 wrote them", .text = "[\"1.5000000000000\",\"-0.2500000000000\"]", .vector = "[1.5,-0.25]"},
  {.name = "a number and a string", .text = "[1,\"2.5\"]", .vector = "[1,2.5]"},
  {.name = "a zero with a sign", .text = "[-0,0,\"-0\"]", .vector = "[-0,0,-0]"},
  {.name = "numbers that are too small", .text = "[1e-400,-1e-400,\"1e-400\"]", .vector = "[0,-0,0]"},
  {.name = "a string with a plus", .text = "[\"+1.5\"]", .vector = "[1.5]"},
  {.name = "a string without a digit before the point", .text = "[\".5\"]", .vector = "[0.5]"},
  {.name = "a string without a digit behind the point", .text = "[\"1.\"]", .vector = "[1]"},
  {.name = "a string with a zero before the number", .text = "[\"01\"]", .vector = "[1]"},
  {.name = "a whole number above 2^53", .text = "[9007199254740993,\"9007199254740993\"]", .vector = "[9007199254740992,9007199254740992]"},

  /**
   * A matrix.
   */
  {.name = "two rows of three numbers", .text = "[[1,2,3],[4,5,6.5]]", .matrix = "[[1,2,3],[4,5,6.5]]"},
  {.name = "three rows of one number", .text = "[[1],[2],[3]]", .matrix = "[[1],[2],[3]]"},
  {.name = "a matrix of one number", .text = "[[7]]", .matrix = "[[7]]"},
  {.name = "rows of strings, as version 1 wrote them", .text = "[[\"1.5000000000000\"],[\"-0.2500000000000\"]]", .matrix = "[[1.5],[-0.25]]"},

  /**
   * No JSON, or something else than an array.
   */
  {.name = "no text", .text = NULL},
  {.name = "an empty text", .text = ""},
  {.name = "an array that doesn't end", .text = "[1"},
  {.name = "a bracket too many", .text = "[1]]"},
  {.name = "a comma too many", .text = "[1,]"},
  {.name = "a number with a plus", .text = "[+1.5]"},
  {.name = "a number without a digit before the point", .text = "[.5]"},
  {.name = "a number without a digit behind the point", .text = "[1.]"},
  {.name = "a number with a zero before it", .text = "[01]"},
  {.name = "a null", .text = "null"},
  {.name = "a number", .text = "7"},
  {.name = "a string", .text = "\"1\""},
  {.name = "an object with a number", .text = "{\"a\":1}"},
  {.name = "an object with a vector", .text = "{\"a\":[1]}"},
  {.name = "an object without members", .text = "{}"},

  /**
   * Elements that are no numbers.
   */
  {.name = "an empty array", .text = "[]"},
  {.name = "a null as an element", .text = "[null]"},
  {.name = "a null behind a number", .text = "[1,null]"},
  {.name = "true as an element", .text = "[true]"},
  {.name = "an object as an element", .text = "[{}]"},
  {.name = "an object with a member as an element", .text = "[{\"a\":1}]"},
  {.name = "a row behind a number", .text = "[1,[2]]"},
  {.name = "an empty string", .text = "[\"\"]"},
  {.name = "a word", .text = "[\"abc\"]"},
  {.name = "a string with letters behind the number", .text = "[\"12abc\"]"},
  {.name = "a string with a space before the number", .text = "[\" 1.5\"]"},
  {.name = "a string with a space behind the number", .text = "[\"1.5 \"]"},
  {.name = "a string with a comma as its decimal sign", .text = "[\"1,5\"]"},
  {.name = "a string with hexadecimal digits", .text = "[\"0x10\"]"},
  {.name = "a string that says nan", .text = "[\"nan\"]"},
  {.name = "a string that says inf", .text = "[\"inf\"]"},
  {.name = "a number that is too large", .text = "[1e999]"},
  {.name = "a string with a number that is too large", .text = "[\"1e999\"]"},

  /**
   * Rows that make no matrix.
   */
  {.name = "a row without numbers", .text = "[[]]"},
  {.name = "two rows without numbers", .text = "[[],[]]"},
  {.name = "a second row without numbers", .text = "[[1,2],[]]"},
  {.name = "a second row that is shorter", .text = "[[1,2],[3]]"},
  {.name = "a second row that is longer", .text = "[[1],[2,3]]"},
  {.name = "a number where the second row belongs", .text = "[[1],2]"},
  {.name = "an object where the second row belongs", .text = "[[1],{\"a\":2}]"},
  {.name = "a null as the first number of a matrix", .text = "[[null,2],[3,4]]"},
  {.name = "a null as the last number of a matrix", .text = "[[1,2],[3,null]]"},
  {.name = "an array where a number of a matrix belongs", .text = "[[[1]]]"},
  {.name = "a word in a row", .text = "[[\"abc\"]]"},
  {.name = "a number that is too large in a row", .text = "[[1e999]]"},
};

/**
 * Give both readers a text, and compare what is written again.
 *
 * @param const struct text_case *test
 *   The text with both answers.
 * @param const char *language
 *   What the lines call the language of the program.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_text(const struct text_case *test, const char *language) {
  struct json_error error;
  struct vector *vector = read_vector_text(test->text, &error);
  char *vector_text = write_vector_text(vector, NULL);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s, %s: the vector", test->name, language); // Each name fits, here and below.
  size_t failure_count = unit_test_text(name, vector_text, test->vector);

  // A reader that takes more than it should doesn't hide behind a writer that refuses it.
  bool is_right_vector = (vector == NULL) == (test->vector == NULL) && (error.status == JSON_OK) == (vector != NULL);
  failure_count += unit_test_report(name, "taken or refused as it has to be, and the error says so", is_right_vector);
  allocator_free(vector_text);
  vector_destroy(&vector);

  struct matrix *matrix = read_matrix_text(test->text, &error);
  char *matrix_text = write_matrix_text(matrix, NULL);
  (void)snprintf(name, sizeof(name), "%s, %s: the matrix", test->name, language);
  failure_count += unit_test_text(name, matrix_text, test->matrix);
  bool is_right_matrix = (matrix == NULL) == (test->matrix == NULL) && (error.status == JSON_OK) == (matrix != NULL);
  failure_count += unit_test_report(name, "taken or refused as it has to be, and the error says so", is_right_matrix);
  allocator_free(matrix_text);
  matrix_destroy(&matrix);
  return failure_count;
}

/**
 * Read each text as a vector and as a matrix.
 *
 * @param void *context
 *   The language, for the names of the checks.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts(void *context) {
  const char *language = context;
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(text_cases) / sizeof(text_cases[0]); i++) {
    failure_count += check_text(&text_cases[i], language);
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t run_texts_unit_tests(void) {
  char language[] = "in the first language";
  return check_texts(language);
}

/** {@inheritdoc} */
size_t run_spanish_unit_tests(void) {
  char language[] = "in Spanish";
  return unit_test_in_language("es_ES.utf8", "0,5", check_texts, language);
}

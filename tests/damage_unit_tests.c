/**
 * @file damage_unit_tests.c
 * @brief The tests that change, cut and lengthen a text byte by byte.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "damage_unit_tests.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * How many copies each reader takes. The text as it is comes last and counts too. When a number
 * changes, a reader is stricter or less strict than before: look whether that is right.
 */
#define TAKEN_VECTORS 38
#define TAKEN_MATRICES 50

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
   * How many copies it took so far.
   *
   * @var int taken_count.
   */
  int taken_count;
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
  struct vector *vector = vector_unserialize(text);
  char *new_text = vector_serialize(vector);
  vector_destroy(vector);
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
  struct matrix *matrix = matrix_unserialize(text);
  char *new_text = matrix_serialize(matrix);
  matrix_destroy(matrix);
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
 * @return int
 *   0 when the copy is refused, or comes back the same; otherwise 1.
 */
static int read_copy(const char *text, size_t length, void *context) {
  struct damage_test *test = context;
  char *copy = st_copy_characters(text, length);
  char *first_text = test->rewrite(copy);
  char *second_text = test->rewrite(first_text);
  int is_same = first_text == NULL || (second_text != NULL && strcmp(first_text, second_text) == 0);
  test->taken_count += (first_text != NULL);
  allocator_free(second_text);
  allocator_free(first_text);
  allocator_free(copy);
  return is_same == 0;
}

/**
 * Give a reader every damaged copy of a text.
 *
 * @param const char *name
 *   What the text is.
 * @param const char *text
 *   The text.
 * @param rewrite_function rewrite
 *   The function under test.
 * @param int expected_count
 *   How many copies it takes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_copies(const char *name, const char *text, rewrite_function rewrite, int expected_count) {
  struct damage_test test = {.rewrite = rewrite, .taken_count = 0};
  size_t length = strlen(text);
  int failure_count = unit_test_damaged_texts(name, text, length, read_copy, &test);
  char line[NAME_SIZE];
  (void)snprintf(line, sizeof(line), "%d copies are taken (%d)", expected_count, test.taken_count); // Every int fits.
  return failure_count + unit_test_report(name, test.taken_count == expected_count, line);
}

/** {@inheritdoc} */
int run_damage_unit_tests(void) {
  int failure_count = check_copies("damaged copies of a vector", "[\"1.5\",\"-2.5\",\"0.25\",\"1e308\"]", rewrite_vector, TAKEN_VECTORS);
  failure_count += check_copies("damaged copies of a matrix", "[[-1.5,0.25,2.5],[-3.5,4.5,1e308]]", rewrite_matrix, TAKEN_MATRICES);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

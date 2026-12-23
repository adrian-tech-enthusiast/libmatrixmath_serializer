#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/matrixmath_serializer.h"
#include "language_unit_tests.h"

/**
 * The numbers of the tests, as this library writes them.
 */
#define VECTOR_TEXT "[1.5,-0.25]"
#define MATRIX_TEXT "[[1.5],[-0.25]]"

/**
 * Reports one check.
 *
 * @param int passed
 *   1 when the check passed, otherwise 0.
 * @param const char *name
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report(int passed, const char *name) {
  printf("%s: in Spanish, %s\n", (passed == 1) ? "PASS" : "FAIL", name);
  return (passed == 1) ? 0 : 1;
}

/**
 * Reads a vector, and compares what it gives when it is written again.
 *
 * @param const char *name
 *   What is read.
 * @param struct vector *vector_object
 *   The vector that was read, or NULL. It is destroyed here.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_vector(const char *name, struct vector *vector_object) {
  char *text = vector_serialize(vector_object);
  const int is_right = (text != NULL && strcmp(text, VECTOR_TEXT) == 0);
  allocator_free(text);
  vector_destroy(vector_object);
  return report(is_right, name);
}

/**
 * Reads a matrix, and compares what it gives when it is written again.
 *
 * @param const char *name
 *   What is read.
 * @param struct matrix *matrix_object
 *   The matrix that was read, or NULL. It is destroyed here.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_matrix(const char *name, struct matrix *matrix_object) {
  char *text = matrix_serialize(matrix_object);
  const int is_right = (text != NULL && strcmp(text, MATRIX_TEXT) == 0);
  allocator_free(text);
  matrix_destroy(matrix_object);
  return report(is_right, name);
}

/** {@inheritdoc} */
int run_language_unit_tests(void) {
  printf("------------ Numbers in Spanish. ------------\n");
  const char *language = setlocale(LC_ALL, "es_ES.utf8");
  const struct lconv *signs = localeconv();
  if (language == NULL || strcmp(signs->decimal_point, ",") != 0) {
    printf("FAIL: the program can't be set to Spanish.\n");
    return EXIT_FAILURE;
  }
  char vector_numbers[] = VECTOR_TEXT;
  char vector_strings[] = "[\"1.5\",\"-0.25\"]";
  char matrix_numbers[] = MATRIX_TEXT;
  char matrix_strings[] = "[[\"1.5\"],[\"-0.25\"]]";
  char comma_string[] = "[\"1,5\"]";
  int failures = 0;
  struct vector *vector_object = vector_unserialize(vector_numbers);
  failures += check_vector("a vector of numbers", vector_object);
  vector_object = vector_unserialize(vector_strings);
  failures += check_vector("a vector of strings, as version 1 wrote it", vector_object);
  struct matrix *matrix_object = matrix_unserialize(matrix_numbers);
  failures += check_matrix("a matrix of numbers", matrix_object);
  matrix_object = matrix_unserialize(matrix_strings);
  failures += check_matrix("a matrix of strings, as version 1 wrote it", matrix_object);
  vector_object = vector_unserialize(comma_string);
  failures += report(vector_object == NULL, "a string with a comma is refused");
  vector_destroy(vector_object);

  // The language that every program starts with.
  const char *first_language = setlocale(LC_ALL, "C");
  failures += report(first_language != NULL, "the program goes back to its first language");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

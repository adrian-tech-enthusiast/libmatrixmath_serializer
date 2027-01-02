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
 * @file allocation_unit_tests.c
 * @brief The tests in which memory is missing.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <json_find.h>
#include <json_status_codes.h>
#include <json_text.h>
#include <json_tree.h>
#include <matrixmath.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/matrixmath_serializer.h"
#include "allocation_unit_tests.h"
#include "json_texts.h"

/**
 * The texts of the jobs.
 */
#define VECTOR_TEXT "[1.5,-2.5,0.25]"
#define MATRIX_TEXT "[[1.5,-2.5],[0.25,8]]"
#define OLD_VECTOR_TEXT "[\"1.5\",\"-2.5\",\"0.25\"]"

/**
 * The most rounds of a job, which is more than any of them needs. How often a job asks for memory
 * is up to the libraries below this one, so the tests print the number and ask for none.
 */
#define MOST_ROUNDS 1000

/**
 * The characters of a number that is longer than any program writes.
 */
#define LONG_LENGTH 5000

/**
 * What stands in an object before it is filled.
 */
#define OLD_VALUE 77.5

/**
 * What the jobs read and write.
 */
struct operands {

  /**
   * A vector, which is written.
   *
   * @var const struct vector *vector.
   */
  const struct vector *vector;

  /**
   * A matrix, which is written.
   *
   * @var const struct matrix *matrix.
   */
  const struct matrix *matrix;

  /**
   * The node of the same vector, which is read.
   *
   * @var const struct json *vector_node.
   */
  const struct json *vector_node;

  /**
   * The node of the same matrix, which is read.
   *
   * @var const struct json *matrix_node.
   */
  const struct json *matrix_node;

  /**
   * An array with the number 1.5 as a string with LONG_LENGTH characters. To read it, libstr needs
   * memory in a language with another decimal sign.
   *
   * @var const struct json *long_node.
   */
  const struct json *long_node;
};

/**
 * A job that asks for memory.
 */
struct memory_job {

  /**
   * What the job does.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job, and destroys everything.
   *
   * @var allocator_job_function run.
   */
  allocator_job_function run;
};

/**
 * Say how a job ended that creates one thing.
 *
 * @param bool is_created
 *   True when the thing is there.
 * @param bool is_right
 *   True when it is the right one.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result give_result(bool is_created, bool is_right) {
  if (!is_created) {
    return ALLOCATOR_JOB_FAILED;
  }
  return is_right ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Say how a job ended that got nothing.
 *
 * @param const struct json_error *error
 *   What the function said about it.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_FAILED when the status and the sentence name the memory, otherwise
 *   ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result give_failure(const struct json_error *error) {
  bool is_about_memory = error->status == JSON_NO_MEMORY && strcmp(error->reason, "there is not enough memory") == 0;
  return is_about_memory ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Compare a vector with the one of the operands, and destroy it.
 *
 * @param struct vector *vector
 *   The vector, or NULL.
 * @param const struct vector *expected
 *   The right one.
 * @param const struct json_error *error
 *   What the function said about it.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result take_vector(struct vector *vector, const struct vector *expected, const struct json_error *error) {
  if (vector == NULL) {
    return give_failure(error);
  }
  bool is_right = (vector->count == expected->count);
  for (size_t i = 0; i < expected->count && is_right; i++) {
    is_right = unit_test_is_same_number(vector->items[i], expected->items[i]);
  }
  enum allocator_job_result result = give_result(true, is_right);
  vector_destroy(&vector);
  return result;
}

/**
 * Compare a matrix with the one of the operands, and destroy it.
 *
 * @param struct matrix *matrix
 *   The matrix, or NULL.
 * @param const struct matrix *expected
 *   The right one.
 * @param const struct json_error *error
 *   What the function said about it.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result take_matrix(struct matrix *matrix, const struct matrix *expected, const struct json_error *error) {
  if (matrix == NULL) {
    return give_failure(error);
  }
  bool is_right = matrix->row_count == expected->row_count && matrix->column_count == expected->column_count;
  size_t value_count = expected->row_count * expected->column_count;
  for (size_t i = 0; i < value_count && is_right; i++) {
    is_right = unit_test_is_same_number(matrix->items[i], expected->items[i]);
  }
  enum allocator_job_result result = give_result(true, is_right);
  matrix_destroy(&matrix);
  return result;
}

/**
 * Compare a text, and free it.
 *
 * @param char *text
 *   The text, or NULL.
 * @param const char *expected
 *   The right one.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result take_text(char *text, const char *expected) {
  bool is_right = text != NULL && strcmp(text, expected) == 0;
  enum allocator_job_result result = give_result(text != NULL, is_right);
  allocator_free(text);
  return result;
}

/**
 * Create the node of the vector, and put it into an object.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_vector_member(void *context) {
  const struct operands *operands = context;
  struct json *object = json_object();
  struct json *array = vector_to_json(operands->vector);
  json_object_add(object, "w", array);
  const struct json *member = json_find(object, "w");
  bool is_added = (member != NULL);
  size_t count = json_count(member);
  json_destroy(&object);
  return give_result(is_added, count == 3);
}

/**
 * Create the node of the matrix, and put it into an object.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_matrix_member(void *context) {
  const struct operands *operands = context;
  struct json *object = json_object();
  struct json *array = matrix_to_json(operands->matrix);
  json_object_add(object, "w", array);
  const struct json *member = json_find(object, "w");
  bool is_added = (member != NULL);
  size_t count = json_count(member);
  json_destroy(&object);
  return give_result(is_added, count == 2);
}

/**
 * Write the vector as a text.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_vector(void *context) {
  const struct operands *operands = context;
  char *text = write_vector_text(operands->vector, NULL);
  return take_text(text, VECTOR_TEXT);
}

/**
 * Write the matrix as a text.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result write_matrix(void *context) {
  const struct operands *operands = context;
  char *text = write_matrix_text(operands->matrix, NULL);
  return take_text(text, MATRIX_TEXT);
}

/**
 * Read the vector from its node.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result read_vector_node(void *context) {
  const struct operands *operands = context;
  struct json_error error;
  struct vector *vector = vector_from_json(operands->vector_node, &error);
  return take_vector(vector, operands->vector, &error);
}

/**
 * Read the matrix from its node.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result read_matrix_node(void *context) {
  const struct operands *operands = context;
  struct json_error error;
  struct matrix *matrix = matrix_from_json(operands->matrix_node, &error);
  return take_matrix(matrix, operands->matrix, &error);
}

/**
 * Read the vector from a text.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result read_vector(void *context) {
  const struct operands *operands = context;
  struct json_error error;
  struct vector *vector = read_vector_text(VECTOR_TEXT, &error);
  return take_vector(vector, operands->vector, &error);
}

/**
 * Read the matrix from a text.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result read_matrix(void *context) {
  const struct operands *operands = context;
  struct json_error error;
  struct matrix *matrix = read_matrix_text(MATRIX_TEXT, &error);
  return take_matrix(matrix, operands->matrix, &error);
}

/**
 * Read the vector from strings, for which a language with a comma needs more memory.
 *
 * @param void *context
 *   The const struct operands *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result read_old_vector(void *context) {
  const struct operands *operands = context;
  struct json_error error;
  struct vector *vector = read_vector_text(OLD_VECTOR_TEXT, &error);
  return take_vector(vector, operands->vector, &error);
}

/**
 * Read a number with very many characters.
 *
 * @param void *context
 *   The struct operands.
 *
 * @return enum allocator_job_result
 *   The result.
 */
static enum allocator_job_result read_long_number(void *context) {
  const struct operands *operands = context;
  double value = 1.5;
  const struct vector expected = {.items = &value, .count = 1};
  struct json_error error;
  struct vector *vector = vector_from_json(operands->long_node, &error);
  return take_vector(vector, &expected, &error);
}

/**
 * Say how a job ended that fills an object.
 *
 * @param enum json_status status
 *   The answer.
 * @param const struct json_error *error
 *   What the function said about it.
 * @param const double *values
 *   The values of the object, which were OLD_VALUE.
 * @param const double *expected
 *   The values of the array.
 * @param size_t count
 *   The number of values.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result give_filled(enum json_status status, const struct json_error *error, const double *values, const double *expected, size_t count) {
  size_t new_count = 0;
  size_t old_count = 0;
  for (size_t i = 0; i < count; i++) {
    new_count += unit_test_is_same_number(values[i], expected[i]) ? 1 : 0;
    old_count += unit_test_is_same_number(values[i], OLD_VALUE) ? 1 : 0;
  }
  if (status == JSON_OK) {
    return give_result(true, new_count == count);
  }
  return (old_count == count) ? give_failure(error) : ALLOCATOR_JOB_WRONG;
}

/**
 * Fill a vector. Without memory its values are as before.
 *
 * @param void *context
 *   The struct operands.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result fill_vector(void *context) {
  const struct operands *operands = context;
  double values[3] = {OLD_VALUE, OLD_VALUE, OLD_VALUE};
  struct vector vector = {.items = values, .count = 3};
  struct json_error error;
  enum json_status status = vector_read_json(operands->vector_node, &vector, &error);
  return give_filled(status, &error, values, operands->vector->items, 3);
}

/**
 * Fill a matrix. Without memory its values are as before.
 *
 * @param void *context
 *   The struct operands.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result fill_matrix(void *context) {
  const struct operands *operands = context;
  double values[4] = {OLD_VALUE, OLD_VALUE, OLD_VALUE, OLD_VALUE};
  struct matrix matrix = {.items = values, .row_count = 2, .column_count = 2};
  struct json_error error;
  enum json_status status = matrix_read_json(operands->matrix_node, &matrix, &error);
  return give_filled(status, &error, values, operands->matrix->items, 4);
}

/**
 * Let each request of a job fail in turn: once alone, and once with all requests after it.
 *
 * @param const struct memory_job *job
 *   The job.
 * @param struct operands *operands
 *   What the job gets.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_job(const struct memory_job *job, struct operands *operands) {
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = job->run, .context = operands, .request_count = 0, .most_rounds = MOST_ROUNDS};
  struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &counted_job);
  return unit_test_report(job->name, result.text, result.is_right);
}

/**
 * Read strings in the language of the program, which has another decimal sign than JSON. Only there
 * does a very long number need memory.
 *
 * @param void *context
 *   What the jobs read, a struct operands.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_spanish_jobs(void *context) {
  const struct memory_job string_job = {.name = "json_decode() and vector_from_json() of strings in Spanish", .run = read_old_vector};
  size_t failure_count = check_job(&string_job, context);
  const struct memory_job long_job = {.name = "vector_from_json() of a very long number in Spanish", .run = read_long_number};
  return failure_count + check_job(&long_job, context);
}

/**
 * Run all jobs.
 *
 * @param struct operands *operands
 *   What the jobs read and write.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_jobs(struct operands *operands) {
  static const struct memory_job jobs[] = {
    {.name = "vector_to_json()", .run = write_vector_member},
    {.name = "matrix_to_json()", .run = write_matrix_member},
    {.name = "vector_to_json() and json_encode()", .run = write_vector},
    {.name = "matrix_to_json() and json_encode()", .run = write_matrix},
    {.name = "vector_from_json()", .run = read_vector_node},
    {.name = "matrix_from_json()", .run = read_matrix_node},
    {.name = "vector_read_json()", .run = fill_vector},
    {.name = "matrix_read_json()", .run = fill_matrix},
    {.name = "json_decode() and vector_from_json()", .run = read_vector},
    {.name = "json_decode() and matrix_from_json()", .run = read_matrix},
    {.name = "json_decode() and vector_from_json() of strings", .run = read_old_vector},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], operands);
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t run_allocation_unit_tests(void) {
  double vector_values[] = {1.5, -2.5, 0.25};
  const struct vector vector = {.items = vector_values, .count = 3};
  double matrix_values[] = {1.5, -2.5, 0.25, 8.0};
  const struct matrix matrix = {.items = matrix_values, .row_count = 2, .column_count = 2};
  struct json *vector_node = json_decode(VECTOR_TEXT, NULL);
  struct json *matrix_node = json_decode(MATRIX_TEXT, NULL);

  // 1.5 and very many zeros behind it.
  char long_text[LONG_LENGTH + 1];
  memset(long_text, '0', LONG_LENGTH);
  memcpy(long_text, "1.5", 3);
  long_text[LONG_LENGTH] = '\0';
  struct json *long_node = json_array();
  struct json *long_number = json_string(long_text);
  json_array_add(long_node, long_number);
  struct operands operands = {.vector = &vector, .matrix = &matrix, .vector_node = vector_node, .matrix_node = matrix_node, .long_node = long_node};
  size_t failure_count = check_jobs(&operands);
  failure_count += unit_test_in_language("es_ES.utf8", "0,5", check_spanish_jobs, &operands);
  json_destroy(&vector_node);
  json_destroy(&matrix_node);
  json_destroy(&long_node);
  return failure_count;
}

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

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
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
 * @param int is_created
 *   1 when the thing is there, otherwise 0.
 * @param int is_right
 *   1 when it is the right one.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result give_result(int is_created, int is_right) {
  if (is_created == 0) {
    return ALLOCATOR_JOB_FAILED;
  }
  return (is_right != 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Compare a vector with the one of the operands, and destroy it.
 *
 * @param struct vector *vector
 *   The vector, or NULL.
 * @param const struct vector *expected
 *   The right one.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result take_vector(struct vector *vector, const struct vector *expected) {
  int is_right = vector != NULL && vector->count == expected->count;
  for (int i = 0; i < expected->count && is_right != 0; i++) {
    is_right = unit_test_is_same_number(vector->items[i], expected->items[i]);
  }
  enum allocator_job_result result = give_result(vector != NULL, is_right);
  vector_destroy(vector);
  return result;
}

/**
 * Compare a matrix with the one of the operands, and destroy it.
 *
 * @param struct matrix *matrix
 *   The matrix, or NULL.
 * @param const struct matrix *expected
 *   The right one.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result take_matrix(struct matrix *matrix, const struct matrix *expected) {
  int is_right = matrix != NULL && matrix->rows == expected->rows && matrix->columns == expected->columns;
  int value_count = expected->rows * expected->columns;
  for (int i = 0; i < value_count && is_right != 0; i++) {
    is_right = unit_test_is_same_number(matrix->items[i], expected->items[i]);
  }
  enum allocator_job_result result = give_result(matrix != NULL, is_right);
  matrix_destroy(matrix);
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
  int is_right = text != NULL && strcmp(text, expected) == 0;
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
  int status = json_object_add(object, "w", array);
  const struct json *member = json_find_node(object, "w", '\0');
  size_t count = json_count(member);
  json_destroy(object);
  return give_result(status == 0, count == 3);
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
  int status = json_object_add(object, "w", array);
  const struct json *member = json_find_node(object, "w", '\0');
  size_t count = json_count(member);
  json_destroy(object);
  return give_result(status == 0, count == 2);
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
  char *text = write_vector_text(operands->vector);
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
  char *text = write_matrix_text(operands->matrix);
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
  struct vector *vector = vector_from_json(operands->vector_node);
  return take_vector(vector, operands->vector);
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
  struct matrix *matrix = matrix_from_json(operands->matrix_node);
  return take_matrix(matrix, operands->matrix);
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
  struct vector *vector = read_vector_text(VECTOR_TEXT);
  return take_vector(vector, operands->vector);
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
  struct matrix *matrix = read_matrix_text(MATRIX_TEXT);
  return take_matrix(matrix, operands->matrix);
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
  struct vector *vector = read_vector_text(OLD_VECTOR_TEXT);
  return take_vector(vector, operands->vector);
}

/**
 * Let each request of a job fail in turn: once alone, and once with all requests after it.
 *
 * @param const struct memory_job *job
 *   The job.
 * @param struct operands *operands
 *   What the job gets.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_job(const struct memory_job *job, struct operands *operands) {
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = job->run, .context = operands, .request_count = 0, .most_rounds = MOST_ROUNDS};
  char text[ALLOCATOR_COUNTER_TEXT_SIZE];
  int is_right = allocator_counter_fail_both_ways(counter, &counted_job, text, sizeof(text));
  return unit_test_report(job->name, is_right, text);
}

/**
 * Run all jobs.
 *
 * @param struct operands *operands
 *   What the jobs read and write.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_jobs(struct operands *operands) {
  static const struct memory_job jobs[] = {
    {.name = "vector_to_json()", .run = write_vector_member},
    {.name = "matrix_to_json()", .run = write_matrix_member},
    {.name = "vector_to_json() and json_encode()", .run = write_vector},
    {.name = "matrix_to_json() and json_encode()", .run = write_matrix},
    {.name = "vector_from_json()", .run = read_vector_node},
    {.name = "matrix_from_json()", .run = read_matrix_node},
    {.name = "json_decode() and vector_from_json()", .run = read_vector},
    {.name = "json_decode() and matrix_from_json()", .run = read_matrix},
    {.name = "json_decode() and vector_from_json() of strings", .run = read_old_vector},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], operands);
  }
  failure_count += unit_test_enter_language("es_ES.utf8", "0,5");
  const struct memory_job spanish_job = {.name = "json_decode() and vector_from_json() of strings in Spanish", .run = read_old_vector};
  failure_count += check_job(&spanish_job, operands);
  unit_test_leave_language();
  return failure_count;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  double vector_values[] = {1.5, -2.5, 0.25};
  const struct vector vector = {.items = vector_values, .count = 3};
  double matrix_values[] = {1.5, -2.5, 0.25, 8.0};
  const struct matrix matrix = {.items = matrix_values, .rows = 2, .columns = 2};
  struct json *vector_node = json_decode(VECTOR_TEXT);
  struct json *matrix_node = json_decode(MATRIX_TEXT);
  struct operands operands = {.vector = &vector, .matrix = &matrix, .vector_node = vector_node, .matrix_node = matrix_node};
  int failure_count = check_jobs(&operands);
  json_destroy(vector_node);
  json_destroy(matrix_node);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

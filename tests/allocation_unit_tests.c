/**
 * @file allocation_unit_tests.c
 * @brief The tests in which memory is missing.
 */

#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "allocation_unit_tests.h"

/**
 * The most rounds of a job, above the number of requests of each one.
 */
#define MOST_ROUNDS 200

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * The texts of the jobs.
 */
#define VECTOR_TEXT "[1.5,-2.5,0.25]"
#define MATRIX_TEXT "[[1.5,-2.5],[0.25,8]]"
#define OLD_VECTOR_TEXT "[\"1.5\",\"-2.5\",\"0.25\"]"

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

  /**
   * How often it asks for memory.
   *
   * @var size_t request_count.
   */
  size_t request_count;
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
  char *text = vector_serialize(operands->vector);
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
  char *text = matrix_serialize(operands->matrix);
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
  struct vector *vector = vector_unserialize(VECTOR_TEXT);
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
  struct matrix *matrix = matrix_unserialize(MATRIX_TEXT);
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
  struct vector *vector = vector_unserialize(OLD_VECTOR_TEXT);
  return take_vector(vector, operands->vector);
}

/**
 * Let each request of a job fail once.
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
  struct allocator_counter_report report = allocator_counter_fail_each(counter, job->run, operands, MOST_ROUNDS);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "asks for memory %zu times (%zu)", job->request_count, report.failed_count);  // The room is enough for each number, here and below.
  int failure_count = unit_test_report(job->name, report.failed_count == job->request_count, name);
  (void)snprintf(name, sizeof(name), "says each time when it is missing (%zu wrong, the first is %zu)", report.wrong_count, report.first_wrong);
  return failure_count + unit_test_report(job->name, report.wrong_count == 0, name);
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
    {.name = "vector_to_json()", .run = write_vector_member, .request_count = 6},
    {.name = "matrix_to_json()", .run = write_matrix_member, .request_count = 9},
    {.name = "vector_serialize()", .run = write_vector, .request_count = 6},
    {.name = "matrix_serialize()", .run = write_matrix, .request_count = 9},
    {.name = "vector_from_json()", .run = read_vector_node, .request_count = 2},
    {.name = "matrix_from_json()", .run = read_matrix_node, .request_count = 2},
    {.name = "vector_unserialize()", .run = read_vector, .request_count = 9},
    {.name = "matrix_unserialize()", .run = read_matrix, .request_count = 13},
    {.name = "vector_unserialize() of strings", .run = read_old_vector, .request_count = 9},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], operands);
  }
  const char *language = setlocale(LC_ALL, "es_ES.utf8");
  failure_count += unit_test_report("setlocale()", language != NULL, "the program is set to Spanish for the last job");
  const struct memory_job spanish_job = {.name = "vector_unserialize() of strings in Spanish", .run = read_old_vector, .request_count = 12};
  failure_count += check_job(&spanish_job, operands);
  const char *first_language = setlocale(LC_ALL, "C");
  return failure_count + unit_test_report("setlocale()", first_language != NULL, "the program goes back after the last job");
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

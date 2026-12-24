#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <json.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "allocation_unit_tests.h"

/**
 * Room for the name of a check: its text, and some numbers.
 */
#define NAME_SIZE 256

/**
 * The vector and the matrix of the jobs, as this library writes them.
 */
#define VECTOR_TEXT "[1.5,-2.25]"
#define MATRIX_TEXT "[[1.5,-2.25],[3.5,4.5]]"

/**
 * The number of their values.
 */
#define VECTOR_SIZE 2
#define MATRIX_SIZE 4

/**
 * What a destination holds before a call. Neither the vector nor the matrix has it.
 */
#define UNTOUCHED 99.0

/**
 * How a job can end.
 */
enum job_result {
  JOB_DONE,
  JOB_REFUSED,
  JOB_WRONG
};

/**
 * What the jobs work with.
 */
struct operands {
  /**
   * The vector of VECTOR_TEXT.
   *
   * @var struct vector *vector.
   */
  struct vector *vector;

  /**
   * The matrix of MATRIX_TEXT.
   *
   * @var struct matrix *matrix.
   */
  struct matrix *matrix;

  /**
   * A JSON object with both, under the keys "vector" and "matrix".
   *
   * @var struct json *parent.
   */
  struct json *parent;

  /**
   * The array of the vector in that object.
   *
   * @var struct json *vector_node.
   */
  struct json *vector_node;

  /**
   * The array of the matrix in that object.
   *
   * @var struct json *matrix_node.
   */
  struct json *matrix_node;

  /**
   * A vector that holds only UNTOUCHED before each job.
   *
   * @var struct vector *vector_destination.
   */
  struct vector *vector_destination;

  /**
   * A matrix that holds only UNTOUCHED before each job.
   *
   * @var struct matrix *matrix_destination.
   */
  struct matrix *matrix_destination;
};

/**
 * One job that allocates.
 */
struct allocating_job {
  /**
   * What the job is, for the lines of its checks.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job, and frees everything. JOB_REFUSED says that memory was missing
   * and that the library reported it.
   *
   * @var enum job_result (*run)(const struct operands *operands).
   */
  enum job_result (*run)(const struct operands *operands);

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Says whether two lists of numbers are the same.
 *
 * @param const double *values
 *   The numbers.
 * @param const double *expected
 *   The right ones.
 * @param int count
 *   The number of values in each list.
 *
 * @return int
 *   1 when they are, otherwise 0.
 */
static int has_same_values(const double *values, const double *expected, int count) {
  for (int i = 0; i < count; i++) {
    if (values[i] != expected[i]) {
      return 0;
    }
  }
  return 1;
}

/**
 * Compares a text that a function returned with the right one, and frees it.
 *
 * @param char *text
 *   The text, or NULL.
 * @param const char *expected
 *   The right one.
 *
 * @return enum job_result
 *   JOB_REFUSED for NULL, JOB_DONE for the right text, otherwise JOB_WRONG.
 */
static enum job_result check_text(char *text, const char *expected) {
  if (text == NULL) {
    return JOB_REFUSED;
  }
  const int difference = strcmp(text, expected);
  allocator_free(text);
  return (difference == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Compares the text of a node that a function returned with the right one, and
 * frees the node.
 *
 * @param struct json *node
 *   The node, or NULL.
 * @param const char *expected
 *   The right text.
 *
 * @return enum job_result
 *   JOB_REFUSED for NULL and when the memory for the text is missing, JOB_DONE for
 *   the right text, otherwise JOB_WRONG.
 */
static enum job_result check_node(struct json *node, const char *expected) {
  if (node == NULL) {
    return JOB_REFUSED;
  }
  char *text = json_encode(node);
  json_destroy(node);
  return check_text(text, expected);
}

/**
 * Compares a vector that a function returned with the right one, and frees it.
 *
 * @param struct vector *result
 *   The vector, or NULL.
 * @param const struct vector *expected
 *   The right one.
 *
 * @return enum job_result
 *   JOB_REFUSED for NULL, JOB_DONE for the right vector, otherwise JOB_WRONG.
 */
static enum job_result check_vector(struct vector *result, const struct vector *expected) {
  if (result == NULL) {
    return JOB_REFUSED;
  }
  enum job_result job_result = JOB_WRONG;
  if (result->capacity == expected->capacity) {
    const int is_same = has_same_values(result->items, expected->items, expected->capacity);
    job_result = (is_same == 1) ? JOB_DONE : JOB_WRONG;
  }
  vector_destroy(result);
  return job_result;
}

/**
 * Compares a matrix that a function returned with the right one, and frees it.
 *
 * @param struct matrix *result
 *   The matrix, or NULL.
 * @param const struct matrix *expected
 *   The right one.
 *
 * @return enum job_result
 *   JOB_REFUSED for NULL, JOB_DONE for the right matrix, otherwise JOB_WRONG.
 */
static enum job_result check_matrix(struct matrix *result, const struct matrix *expected) {
  if (result == NULL) {
    return JOB_REFUSED;
  }
  enum job_result job_result = JOB_WRONG;
  if (result->rows == expected->rows && result->columns == expected->columns) {
    const int is_same = has_same_values(result->items, expected->items, expected->rows * expected->columns);
    job_result = (is_same == 1) ? JOB_DONE : JOB_WRONG;
  }
  matrix_destroy(result);
  return job_result;
}

/**
 * Writes a vector as a text.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_vector(const struct operands *operands) {
  char *text = vector_serialize(operands->vector);
  return check_text(text, VECTOR_TEXT);
}

/**
 * Writes a vector as a JSON node.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_vector_node(const struct operands *operands) {
  struct json *node = vector_serialize_to_json(operands->vector);
  return check_node(node, VECTOR_TEXT);
}

/**
 * Writes a vector as a member of a JSON object.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_vector_member(const struct operands *operands) {
  struct json *member = vector_serialize_to_json_object("vector", operands->vector);
  return check_node(member, "{\"vector\":" VECTOR_TEXT "}");
}

/**
 * Reads a vector from a text.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_vector(const struct operands *operands) {
  struct vector *result = vector_unserialize(VECTOR_TEXT);
  return check_vector(result, operands->vector);
}

/**
 * Reads a vector from a JSON node.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_vector_node(const struct operands *operands) {
  struct vector *result = vector_unserialize_from_json_object(operands->vector_node);
  return check_vector(result, operands->vector);
}

/**
 * Reads a vector from a member of a JSON object.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_vector_member(const struct operands *operands) {
  struct vector *result = vector_get_and_unserialize_from_json_object("vector", operands->parent);
  return check_vector(result, operands->vector);
}

/**
 * Writes a matrix as a text.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_matrix(const struct operands *operands) {
  char *text = matrix_serialize(operands->matrix);
  return check_text(text, MATRIX_TEXT);
}

/**
 * Writes a matrix as a JSON node.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_matrix_node(const struct operands *operands) {
  struct json *node = matrix_serialize_to_json(operands->matrix);
  return check_node(node, MATRIX_TEXT);
}

/**
 * Writes a matrix as a member of a JSON object.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result write_matrix_member(const struct operands *operands) {
  struct json *member = matrix_serialize_to_json_object("matrix", operands->matrix);
  return check_node(member, "{\"matrix\":" MATRIX_TEXT "}");
}

/**
 * Reads a matrix from a text.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_matrix(const struct operands *operands) {
  struct matrix *result = matrix_unserialize(MATRIX_TEXT);
  return check_matrix(result, operands->matrix);
}

/**
 * Reads a matrix from a JSON node.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_matrix_node(const struct operands *operands) {
  struct matrix *result = matrix_unserialize_from_json_object(operands->matrix_node);
  return check_matrix(result, operands->matrix);
}

/**
 * Reads a matrix from a member of a JSON object.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_matrix_member(const struct operands *operands) {
  struct matrix *result = matrix_get_and_unserialize_from_json_object("matrix", operands->parent);
  return check_matrix(result, operands->matrix);
}

/**
 * Reads a member of a JSON object into a vector that is there. A refused call must
 * leave it as it was.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result copy_vector_member(const struct operands *operands) {
  struct vector *destination = operands->vector_destination;
  const int status = vector_set_from_json_object(destination, "vector", operands->parent);
  if (status != 0) {
    return (destination->items[0] == UNTOUCHED && destination->items[1] == UNTOUCHED) ? JOB_REFUSED : JOB_WRONG;
  }
  const int is_same = has_same_values(destination->items, operands->vector->items, VECTOR_SIZE);
  // Both positions are inside the vector, so no call can fail.
  (void)vector_set(destination, 0, UNTOUCHED);
  (void)vector_set(destination, 1, UNTOUCHED);
  return (is_same == 1) ? JOB_DONE : JOB_WRONG;
}

/**
 * Reads a member of a JSON object into a matrix that is there. A refused call must
 * leave it as it was.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result copy_matrix_member(const struct operands *operands) {
  struct matrix *destination = operands->matrix_destination;
  const double untouched_values[] = {UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED};
  const int status = matrix_set_from_json_object(destination, "matrix", operands->parent);
  if (status != 0) {
    const int is_untouched = has_same_values(destination->items, untouched_values, MATRIX_SIZE);
    return (is_untouched == 1) ? JOB_REFUSED : JOB_WRONG;
  }
  const int is_same = has_same_values(destination->items, operands->matrix->items, MATRIX_SIZE);
  // The matrix has this shape, so the call can't fail.
  (void)matrix_fill(destination, UNTOUCHED);
  return (is_same == 1) ? JOB_DONE : JOB_WRONG;
}

/**
 * Reads a vector of strings in a program that is set to Spanish: there, each number
 * needs memory, because its decimal sign is another one.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result read_strings_in_spanish(const struct operands *operands) {
  const char *language = setlocale(LC_ALL, "es_ES.utf8");
  struct vector *result = vector_unserialize("[\"1.5\",\"-2.25\"]");
  const char *first_language = setlocale(LC_ALL, "C");
  const enum job_result job_result = check_vector(result, operands->vector);
  return (language != NULL && first_language != NULL) ? job_result : JOB_WRONG;
}

/**
 * Does one job with enough memory, and then with each of its allocations failing:
 * first only that one, and then all from that one on.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param const struct operands *operands
 *   What the job works with.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 *
 * @return int
 *   The number of failures.
 */
static int check_job(const struct allocating_job *job, const struct operands *operands, struct allocator_counter *counter) {
  const size_t earlier_block_count = allocator_counter_blocks(counter);
  const size_t earlier_call_count = allocator_counter_calls(counter);
  const enum job_result result = job->run(operands);
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it asks for memory %zu times (%zu), and gives its result (%d)", job->call_count, call_count, (int)result);
  int failure_count = unit_test_report(job->name, result == JOB_DONE && call_count == job->call_count, name);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    const enum job_result result_of_one = job->run(operands);
    allocator_counter_fail_from(counter, i);
    const enum job_result result_of_all = job->run(operands);
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (result_of_one == JOB_REFUSED && result_of_all == JOB_REFUSED && block_count == earlier_block_count);
    snprintf(name, sizeof(name), "it reports that request %zu fails (%d and %d), and leaves %zu blocks (%zu)", i, (int)result_of_one, (int)result_of_all, earlier_block_count, block_count);
    failure_count += unit_test_report(job->name, is_reported, name);
  }
  return failure_count;
}

/**
 * Does every job.
 *
 * @param const struct operands *operands
 *   What the jobs work with.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 *
 * @return int
 *   The number of failures.
 */
static int check_all_jobs(const struct operands *operands, struct allocator_counter *counter) {
  // A vector or a matrix is two blocks: the object and its values. A JSON node is
  // one, and its value another one.
  const struct allocating_job jobs[] = {
    {"vector_serialize()", write_vector, 7},
    {"vector_serialize_to_json()", write_vector_node, 7},
    {"vector_serialize_to_json_object()", write_vector_member, 9},
    {"vector_unserialize()", read_vector, 11},
    {"vector_unserialize_from_json_object()", read_vector_node, 2},
    {"vector_get_and_unserialize_from_json_object()", read_vector_member, 2},
    {"vector_set_from_json_object()", copy_vector_member, 2},
    {"vector_unserialize() with strings in Spanish", read_strings_in_spanish, 11},
    {"matrix_serialize()", write_matrix, 13},
    {"matrix_serialize_to_json()", write_matrix_node, 13},
    {"matrix_serialize_to_json_object()", write_matrix_member, 15},
    {"matrix_unserialize()", read_matrix, 19},
    {"matrix_unserialize_from_json_object()", read_matrix_node, 2},
    {"matrix_get_and_unserialize_from_json_object()", read_matrix_member, 2},
    {"matrix_set_from_json_object()", copy_matrix_member, 2}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], operands, counter);
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  printf("------------ Each allocation fails. ------------\n");
  const double vector_values[VECTOR_SIZE] = {1.5, -2.25};
  const double matrix_values[MATRIX_SIZE] = {1.5, -2.25, 3.5, 4.5};
  const double untouched_values[MATRIX_SIZE] = {UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED};
  struct operands operands = {
    .vector = vector_create(VECTOR_SIZE),
    .matrix = matrix_from_array(matrix_values, 2, 2),
    .parent = json_decode("{\"vector\":" VECTOR_TEXT ",\"matrix\":" MATRIX_TEXT "}"),
    .vector_destination = vector_create_with_value(VECTOR_SIZE, UNTOUCHED),
    .matrix_destination = matrix_from_array(untouched_values, 2, 2)
  };
  operands.vector_node = json_get_array(operands.parent, "vector");
  operands.matrix_node = json_get_array(operands.parent, "matrix");
  const int has_objects = (operands.vector != NULL && operands.matrix != NULL && operands.vector_node != NULL);
  const int has_destinations = (operands.matrix_node != NULL && operands.vector_destination != NULL && operands.matrix_destination != NULL);
  int failure_count = 0;
  if (has_objects == 0 || has_destinations == 0) {
    failure_count = unit_test_report("vector_create()", 0, "the objects for the jobs are created");
  } else {
    memcpy(operands.vector->items, vector_values, sizeof(vector_values));
    failure_count = check_all_jobs(&operands, counter);
  }
  vector_destroy(operands.vector);
  matrix_destroy(operands.matrix);
  json_destroy(operands.parent);
  vector_destroy(operands.vector_destination);
  matrix_destroy(operands.matrix_destination);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

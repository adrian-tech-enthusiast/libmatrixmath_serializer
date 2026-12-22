#include <stdio.h>
#include <stdlib.h>
#include "../include/matrixmath_serializer.h"
#include "matrix_serializer_tests.h"

/**
 * Tests the serialization of a matrix.
 *
 * This function creates a matrix with a given capacity, fills it with values,
 * serializes the matrix to a string, prints the serialized string and the matrix,
 * and then cleans up the allocated memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_serialize_tests() {
  printf("------------ Matrix Serialize Tests. ------------\n");
  // Create an matrix of 2 x 2 elements.
  const int rows = 2;
  const int columns = 2;
  struct matrix *matrix_object = matrix_create(rows, columns);
  // Fill in the matrix.
  matrix_set(matrix_object, 0, 0, 0.0000000000045);
  matrix_set(matrix_object, 0, 1, 320.2519111111193);
  matrix_set(matrix_object, 1, 0, 4.634254238956);
  matrix_set(matrix_object, 1, 1, 83.5793259741265);
  // Serialize the matrix.
  char *matrix_string = matrix_serialize(matrix_object);
  if (matrix_string == NULL) {
    // A failed serialization cleans up and reports failure; falling through
    // would use the destroyed matrix and destroy it a second time.
    matrix_destroy(matrix_object);
    return EXIT_FAILURE;
  }
  // Print the matrix object and the serialized matrix string.
  printf("Serialized Matrix String: %s \n", matrix_string);
  matrix_print(matrix_object);
  // Clear the used memory.
  matrix_destroy(matrix_object);
  free(matrix_string);
  // Return success response.
  return EXIT_SUCCESS;
}

/**
 * Tests the deserialization of a matrix.
 *
 * This function defines a serialized matrix string, deserializes it to a matrix,
 * prints the original string and the resulting matrix, and then cleans up the allocated memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_tests() {
  printf("------------ Matrix Un-Serialize Tests. ------------\n");
  // Define the matrix string representation.
  char *matrix_string = "[[\"0.0000000000045\",\"320.2519111111193\"],[\"4.634254238956\",\"83.5793259741265\"]]";
  // Unserialize the matrix string.
  struct matrix *matrix_object = matrix_unserialize(matrix_string);
  if (matrix_object == NULL) {
    return EXIT_FAILURE;
  }
  // Print the matrix string and the unserialized matrix.
  printf("Matrix String: %s.\n", matrix_string);
  printf("Unserialized ");
  matrix_print(matrix_object);
  // Clear the used memory.
  matrix_destroy(matrix_object);
  return EXIT_SUCCESS;
}

/**
 * Tests that unserializing a malformed JSON input returns NULL.
 *
 * The decoded object belongs to matrix_unserialize(), which destroys it once on
 * every path: a function that destroyed it again would abort the process with a
 * double free on each of these inputs.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_malformed_tests() {
  printf("------------ Matrix Malformed Un-Serialize Tests. ------------\n");
  // An empty array holds no row to unserialize.
  char *empty_array_string = "[]";
  struct matrix *empty_array_result = matrix_unserialize(empty_array_string);
  if (empty_array_result != NULL) {
    matrix_destroy(empty_array_result);
    return EXIT_FAILURE;
  }
  // A null value is not a JSON array.
  char *null_string = "null";
  struct matrix *null_result = matrix_unserialize(null_string);
  if (null_result != NULL) {
    matrix_destroy(null_result);
    return EXIT_FAILURE;
  }
  // A JSON object is not a JSON array.
  char *object_string = "{\"a\":1}";
  struct matrix *object_result = matrix_unserialize(object_string);
  if (object_result != NULL) {
    matrix_destroy(object_result);
    return EXIT_FAILURE;
  }
  // Every malformed input returned NULL, as documented.
  return EXIT_SUCCESS;
}

/**
 * Tests that a failed unserialization leaves the parent JSON object intact.
 *
 * The array under the key belongs to the decoded parent: a failed
 * unserialization must not free it, or the parent's single json_destroy() reads
 * and frees it again.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_child_malformed_tests() {
  printf("------------ Matrix Child Malformed Un-Serialize Tests. ------------\n");
  // Decode an object whose array holds no row.
  char *child_string = "{\"v\":[null]}";
  struct json *parent_object = json_decode(child_string);
  if (parent_object == NULL) {
    return EXIT_FAILURE;
  }
  // The unserialization of the child fails, and the parent must survive it.
  const char *matrix_key = "v";
  struct matrix *child_matrix = matrix_get_and_unserialize_from_json_object(matrix_key, parent_object);
  if (child_matrix != NULL) {
    matrix_destroy(child_matrix);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // The set path reaches the same unserialization and must fail the same way.
  const int rows = 2;
  const int columns = 2;
  struct matrix *destination = matrix_create(rows, columns);
  if (destination == NULL) {
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  int set_status = matrix_set_from_json_object(destination, matrix_key, parent_object);
  if (set_status != 1) {
    matrix_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Clear the used memory: the caller's single json_destroy() frees the parent.
  matrix_destroy(destination);
  json_destroy(parent_object);
  return EXIT_SUCCESS;
}

/**
 * Tests that a valid JSON object unserializes, and the caller frees it once.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_child_valid_tests() {
  printf("------------ Matrix Child Un-Serialize Tests. ------------\n");
  // Decode an object whose array holds two rows of two numbers.
  char *child_string = "{\"v\":[[\"1.5\",\"2.5\"],[\"3.5\",\"4.5\"]]}";
  struct json *parent_object = json_decode(child_string);
  if (parent_object == NULL) {
    return EXIT_FAILURE;
  }
  // Unserialize the matrix under the key.
  const char *matrix_key = "v";
  struct matrix *child_matrix = matrix_get_and_unserialize_from_json_object(matrix_key, parent_object);
  if (child_matrix == NULL) {
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Read the unserialized values.
  double *first_value = matrix_get(child_matrix, 0, 0);
  double *second_value = matrix_get(child_matrix, 0, 1);
  double *third_value = matrix_get(child_matrix, 1, 0);
  double *fourth_value = matrix_get(child_matrix, 1, 1);
  if (first_value == NULL || second_value == NULL) {
    matrix_destroy(child_matrix);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  if (third_value == NULL || fourth_value == NULL) {
    matrix_destroy(child_matrix);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Check the unserialized values.
  if (*first_value != 1.5 || *second_value != 2.5) {
    matrix_destroy(child_matrix);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  if (*third_value != 3.5 || *fourth_value != 4.5) {
    matrix_destroy(child_matrix);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Clear the used memory: the caller's single json_destroy() frees the parent.
  matrix_destroy(child_matrix);
  json_destroy(parent_object);
  return EXIT_SUCCESS;
}

/**
 * Tests that the set path writes the unserialized values over the destination.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_set_from_json_object_tests() {
  printf("------------ Matrix Set From JSON Object Tests. ------------\n");
  // Decode an object whose array holds two rows of two numbers.
  char *child_string = "{\"v\":[[\"1.5\",\"2.5\"],[\"3.5\",\"4.5\"]]}";
  struct json *parent_object = json_decode(child_string);
  if (parent_object == NULL) {
    return EXIT_FAILURE;
  }
  // Create the destination.
  const int rows = 2;
  const int columns = 2;
  struct matrix *destination = matrix_create(rows, columns);
  if (destination == NULL) {
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Fill the destination with a value no expected result holds, so a skipped or
  // accumulated write is seen; the fill only fails on a missing matrix, which
  // the create above rules out.
  const double sentinel_value = 99.0;
  matrix_fill(destination, sentinel_value);
  // Set the unserialized matrix into the destination.
  const char *matrix_key = "v";
  int set_status = matrix_set_from_json_object(destination, matrix_key, parent_object);
  if (set_status != 0) {
    matrix_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Read the destination values.
  double *first_value = matrix_get(destination, 0, 0);
  double *second_value = matrix_get(destination, 0, 1);
  double *third_value = matrix_get(destination, 1, 0);
  double *fourth_value = matrix_get(destination, 1, 1);
  if (first_value == NULL || second_value == NULL) {
    matrix_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  if (third_value == NULL || fourth_value == NULL) {
    matrix_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Check the destination values: the unserialized ones, not the sentinel.
  if (*first_value != 1.5 || *second_value != 2.5) {
    matrix_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  if (*third_value != 3.5 || *fourth_value != 4.5) {
    matrix_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Clear the used memory: the caller's single json_destroy() frees the parent.
  matrix_destroy(destination);
  json_destroy(parent_object);
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int matrix_serializer_tests() {
  if (matrix_serialize_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_unserialize_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_unserialize_malformed_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_child_malformed_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_child_valid_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_set_from_json_object_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

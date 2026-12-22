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
 * Tests that malformed JSON gives NULL.
 *
 * matrix_unserialize() owns the object it decodes, and frees it once. A second free
 * aborts the process.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_malformed_tests(void) {
  printf("------------ Matrix Malformed Un-Serialize Tests. ------------\n");
  char *malformed_strings[] = {"[]", "null", "{\"a\":1}", "[null]", "[[null]]"};
  const int string_count = sizeof malformed_strings / sizeof malformed_strings[0];
  int status = EXIT_SUCCESS;
  for (int i = 0; i < string_count; i++) {
    struct matrix *matrix_object = matrix_unserialize(malformed_strings[i]);
    if (matrix_object != NULL) {
      printf("FAIL: %s gives a matrix, expected NULL.\n", malformed_strings[i]);
      matrix_destroy(matrix_object);
      status = EXIT_FAILURE;
    }
  }
  return status;
}

/**
 * Checks that a matrix holds the 4 values of the child tests.
 *
 * @param const char *case_name
 *   Where the matrix comes from, for the message.
 * @param struct matrix *object
 *   The matrix, or NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS when it does, EXIT_FAILURE otherwise.
 */
static int check_matrix_values(const char *case_name, struct matrix *object) {
  const double expected_values[] = {1.5, 2.5, 3.5, 4.5};
  const int columns = 2;
  for (int i = 0; i < 4; i++) {
    double *value = matrix_get(object, i / columns, i % columns);
    if (value == NULL || *value != expected_values[i]) {
      printf("FAIL: %s: the value %d isn't %.1f.\n", case_name, i, expected_values[i]);
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

/**
 * Tests the functions that read a matrix from a key of a JSON object.
 *
 * The matrix's array belongs to that object, which its caller frees once, here at
 * the end. The array that can't be read comes first, so a function that frees it
 * breaks the reads after it.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_from_json_object_tests(void) {
  printf("------------ Matrix From JSON Object Tests. ------------\n");
  struct json *parent = json_decode("{\"bad\":[[null]],\"good\":[[\"1.5\",\"2.5\"],[\"3.5\",\"4.5\"]]}");
  if (parent == NULL) {
    printf("FAIL: the JSON object isn't decoded.\n");
    return EXIT_FAILURE;
  }
  // A value that no case expects: a write that is skipped or added to shows.
  struct matrix *destination = matrix_create(2, 2);
  matrix_fill(destination, 99.0);
  int status = EXIT_SUCCESS;

  // The array without numbers gives nothing, and the destination stays.
  struct matrix *bad_matrix = matrix_get_and_unserialize_from_json_object("bad", parent);
  int bad_status = matrix_set_from_json_object(destination, "bad", parent);
  if (bad_matrix != NULL || bad_status != 1) {
    printf("FAIL: the array without numbers is accepted.\n");
    status = EXIT_FAILURE;
  }

  // The other one gives its values, in a new matrix and in the destination.
  struct matrix *good_matrix = matrix_get_and_unserialize_from_json_object("good", parent);
  int good_status = matrix_set_from_json_object(destination, "good", parent);
  int new_matrix_status = check_matrix_values("the new matrix", good_matrix);
  int destination_status = check_matrix_values("the destination", destination);
  if (good_status != 0 || new_matrix_status != EXIT_SUCCESS || destination_status != EXIT_SUCCESS) {
    printf("FAIL: the array with numbers isn't read.\n");
    status = EXIT_FAILURE;
  }

  matrix_destroy(bad_matrix);
  matrix_destroy(good_matrix);
  matrix_destroy(destination);
  json_destroy(parent);
  return status;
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
  if (matrix_from_json_object_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

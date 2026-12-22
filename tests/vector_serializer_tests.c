#include <stdio.h>
#include <stdlib.h>
#include "../include/matrixmath_serializer.h"
#include "vector_serializer_tests.h"

/**
 * Tests the serialization of a vector.
 *
 * This function creates a vector with a given capacity, fills it with values,
 * serializes the vector to a string, prints the serialized string and the vector,
 * and then cleans up the allocated memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_serialize_tests() {
  printf("------------ Vector Serialize Tests. ------------\n");
  // Create an vector of #20 elements.
  int capacity = 2;
  struct vector *vector_object = vector_create(capacity);
  // Fill in the vector.
  vector_set(vector_object, 0, 0.0000000000045);
  vector_set(vector_object, 1, 320.2519111111193);
  // Serialize the vector.
  char *vector_string = vector_serialize(vector_object);
  if (vector_string != NULL) {
    printf("Serialized Vector String: %s \n", vector_string);
    free(vector_string);
  }
  // Print the vector.
  vector_print(vector_object);
  // Clear the used memory.
  vector_destroy(vector_object);
  // Return success response.
  return 0;
}

/**
 * Tests the deserialization of a vector.
 *
 * This function defines a serialized vector string, deserializes it to a vector,
 * prints the original string and the resulting vector, and then cleans up the allocated memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_tests() {
  printf("------------ Vector Un-Serialize Tests. ------------\n");
  // Define the vector string representation.
  char *vector_string = "[\"0.0000000000045\",\"320.2519111111193\"]";
  // Unserialize the vector string
  struct vector *vector_object = vector_unserialize(vector_string);
  if (vector_object == NULL) {
    return EXIT_FAILURE;
  }
  printf("Vector String: %s.\n", vector_string);
  // Print the vector.
  printf("Unserialized ");
  vector_print(vector_object);
  // Clear the used memory.
  vector_destroy(vector_object);
  return EXIT_SUCCESS;
}

/**
 * Tests that unserializing a malformed JSON input returns NULL.
 *
 * The decoded object belongs to vector_unserialize(), which destroys it once on
 * every path: a function that destroyed it again would abort the process with a
 * double free on each of these inputs.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_malformed_tests() {
  printf("------------ Vector Malformed Un-Serialize Tests. ------------\n");
  // An empty array holds no number to unserialize.
  char *empty_array_string = "[]";
  struct vector *empty_array_result = vector_unserialize(empty_array_string);
  if (empty_array_result != NULL) {
    vector_destroy(empty_array_result);
    return EXIT_FAILURE;
  }
  // A null value is not a JSON array.
  char *null_string = "null";
  struct vector *null_result = vector_unserialize(null_string);
  if (null_result != NULL) {
    vector_destroy(null_result);
    return EXIT_FAILURE;
  }
  // A JSON object is not a JSON array.
  char *object_string = "{\"a\":1}";
  struct vector *object_result = vector_unserialize(object_string);
  if (object_result != NULL) {
    vector_destroy(object_result);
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
static int vector_child_malformed_tests() {
  printf("------------ Vector Child Malformed Un-Serialize Tests. ------------\n");
  // Decode an object whose array holds no number.
  char *child_string = "{\"v\":[null]}";
  struct json *parent_object = json_decode(child_string);
  if (parent_object == NULL) {
    return EXIT_FAILURE;
  }
  // The unserialization of the child fails, and the parent must survive it.
  const char *vector_key = "v";
  struct vector *child_vector = vector_get_and_unserialize_from_json_object(vector_key, parent_object);
  if (child_vector != NULL) {
    vector_destroy(child_vector);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // The set path reaches the same unserialization and must fail the same way.
  const int capacity = 2;
  struct vector *destination = vector_create(capacity);
  if (destination == NULL) {
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  int set_status = vector_set_from_json_object(destination, vector_key, parent_object);
  if (set_status != 1) {
    vector_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Clear the used memory: the caller's single json_destroy() frees the parent.
  vector_destroy(destination);
  json_destroy(parent_object);
  return EXIT_SUCCESS;
}

/**
 * Tests that a valid JSON object unserializes, and the caller frees it once.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_child_valid_tests() {
  printf("------------ Vector Child Un-Serialize Tests. ------------\n");
  // Decode an object whose array holds two numbers.
  char *child_string = "{\"v\":[\"1.5\",\"2.5\"]}";
  struct json *parent_object = json_decode(child_string);
  if (parent_object == NULL) {
    return EXIT_FAILURE;
  }
  // Unserialize the vector under the key.
  const char *vector_key = "v";
  struct vector *child_vector = vector_get_and_unserialize_from_json_object(vector_key, parent_object);
  if (child_vector == NULL) {
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Read the unserialized values.
  double *first_value = vector_get(child_vector, 0);
  double *second_value = vector_get(child_vector, 1);
  if (first_value == NULL || second_value == NULL) {
    vector_destroy(child_vector);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Check the unserialized values.
  if (*first_value != 1.5 || *second_value != 2.5) {
    vector_destroy(child_vector);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Clear the used memory: the caller's single json_destroy() frees the parent.
  vector_destroy(child_vector);
  json_destroy(parent_object);
  return EXIT_SUCCESS;
}

/**
 * Tests that the set path writes the unserialized values over the destination.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_set_from_json_object_tests() {
  printf("------------ Vector Set From JSON Object Tests. ------------\n");
  // Decode an object whose array holds two numbers.
  char *child_string = "{\"v\":[\"1.5\",\"2.5\"]}";
  struct json *parent_object = json_decode(child_string);
  if (parent_object == NULL) {
    return EXIT_FAILURE;
  }
  // Create the destination filled with a value no expected result holds, so a
  // skipped or accumulated write is seen.
  const int capacity = 2;
  const double sentinel_value = 99.0;
  struct vector *destination = vector_create_with_value(capacity, sentinel_value);
  if (destination == NULL) {
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Set the unserialized vector into the destination.
  const char *vector_key = "v";
  int set_status = vector_set_from_json_object(destination, vector_key, parent_object);
  if (set_status != 0) {
    vector_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Read the destination values.
  double *first_value = vector_get(destination, 0);
  double *second_value = vector_get(destination, 1);
  if (first_value == NULL || second_value == NULL) {
    vector_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Check the destination values: the unserialized ones, not the sentinel.
  if (*first_value != 1.5 || *second_value != 2.5) {
    vector_destroy(destination);
    json_destroy(parent_object);
    return EXIT_FAILURE;
  }
  // Clear the used memory: the caller's single json_destroy() frees the parent.
  vector_destroy(destination);
  json_destroy(parent_object);
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int vector_serializer_tests() {
  if (vector_serialize_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_unserialize_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_unserialize_malformed_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_child_malformed_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_child_valid_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_set_from_json_object_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

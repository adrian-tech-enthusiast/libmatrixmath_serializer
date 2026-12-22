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
 * Tests that malformed JSON gives NULL.
 *
 * vector_unserialize() owns the object it decodes, and frees it once. A second free
 * aborts the process.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_malformed_tests(void) {
  printf("------------ Vector Malformed Un-Serialize Tests. ------------\n");
  char *malformed_strings[] = {"[]", "null", "{\"a\":1}", "[null]"};
  const int string_count = sizeof malformed_strings / sizeof malformed_strings[0];
  int status = EXIT_SUCCESS;
  for (int i = 0; i < string_count; i++) {
    struct vector *vector_object = vector_unserialize(malformed_strings[i]);
    if (vector_object != NULL) {
      printf("FAIL: %s gives a vector, expected NULL.\n", malformed_strings[i]);
      vector_destroy(vector_object);
      status = EXIT_FAILURE;
    }
  }
  return status;
}

/**
 * Checks that a vector holds the 2 values of the child tests.
 *
 * @param const char *case_name
 *   Where the vector comes from, for the message.
 * @param struct vector *object
 *   The vector, or NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS when it does, EXIT_FAILURE otherwise.
 */
static int check_vector_values(const char *case_name, struct vector *object) {
  const double expected_values[] = {1.5, 2.5};
  for (int i = 0; i < 2; i++) {
    double *value = vector_get(object, i);
    if (value == NULL || *value != expected_values[i]) {
      printf("FAIL: %s: the value %d isn't %.1f.\n", case_name, i, expected_values[i]);
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

/**
 * Tests the functions that read a vector from a key of a JSON object.
 *
 * The vector's array belongs to that object, which its caller frees once, here at
 * the end. The array that can't be read comes first, so a function that frees it
 * breaks the reads after it.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_from_json_object_tests(void) {
  printf("------------ Vector From JSON Object Tests. ------------\n");
  struct json *parent = json_decode("{\"bad\":[null],\"good\":[\"1.5\",\"2.5\"]}");
  if (parent == NULL) {
    printf("FAIL: the JSON object isn't decoded.\n");
    return EXIT_FAILURE;
  }
  // A value that no case expects: a write that is skipped or added to shows.
  struct vector *destination = vector_create_with_value(2, 99.0);
  int status = EXIT_SUCCESS;

  // The array without numbers gives nothing, and the destination stays.
  struct vector *bad_vector = vector_get_and_unserialize_from_json_object("bad", parent);
  int bad_status = vector_set_from_json_object(destination, "bad", parent);
  if (bad_vector != NULL || bad_status != 1) {
    printf("FAIL: the array without numbers is accepted.\n");
    status = EXIT_FAILURE;
  }

  // The other one gives its values, in a new vector and in the destination.
  struct vector *good_vector = vector_get_and_unserialize_from_json_object("good", parent);
  int good_status = vector_set_from_json_object(destination, "good", parent);
  int new_vector_status = check_vector_values("the new vector", good_vector);
  int destination_status = check_vector_values("the destination", destination);
  if (good_status != 0 || new_vector_status != EXIT_SUCCESS || destination_status != EXIT_SUCCESS) {
    printf("FAIL: the array with numbers isn't read.\n");
    status = EXIT_FAILURE;
  }

  vector_destroy(bad_vector);
  vector_destroy(good_vector);
  vector_destroy(destination);
  json_destroy(parent);
  return status;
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
  if (vector_from_json_object_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

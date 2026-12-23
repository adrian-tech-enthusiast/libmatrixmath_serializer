#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <allocator.h>
#include "../include/matrixmath_serializer.h"
#include "vector_serializer_unit_tests.h"

/**
 * The longest malformed input below is 7 characters; the width is that plus the NUL terminator.
 */
#define MALFORMED_INPUT_WIDTH 8
/**
 * The longest refused input below is 9 characters; the width is that plus the NUL terminator.
 */
#define REFUSAL_INPUT_WIDTH 10

/**
 * The values a round trip must keep exactly, with their names.
 *
 * sign_matters is 1 for -0.0, whose sign a plain == does not show.
 */
static const struct round_trip_row {
  /**
   * The value that is saved and read back.
   *
   * @var double value.
   */
  double value;

  /**
   * The value's name, for the test's output.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * 1 for -0.0, whose sign a plain == does not show; otherwise 0.
   *
   * @var int sign_matters.
   */
  int sign_matters;
} round_trip_rows[] = {
  {0.1, "0.1", 0},
  {1.0 / 3.0, "1.0/3.0", 0},
  {1e-14, "1e-14", 0},
  {1e300, "1e300", 0},
  {DBL_MIN, "DBL_MIN", 0},
  {DBL_TRUE_MIN, "DBL_TRUE_MIN, a subnormal", 0},
  {DBL_MAX, "DBL_MAX", 0},
  {-0.0, "-0.0", 1},
  {1234567890123456789.0, "a large integer", 0},
};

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
static int vector_serialize_tests(void) {
  printf("------------ Vector Serialize Tests. ------------\n");
  // Create an vector of #20 elements.
  int capacity = 2;
  struct vector *vector_object = vector_create(capacity);
  if (vector_object == NULL) {
    printf("FAIL: the vector is not created.\n");
    return EXIT_FAILURE;
  }
  // Fill in the vector. Both positions are inside it, so no call can fail.
  (void)vector_set(vector_object, 0, 0.0000000000045);
  (void)vector_set(vector_object, 1, 320.2519111111193);
  // Serialize the vector.
  char *vector_string = vector_serialize(vector_object);
  if (vector_string == NULL) {
    printf("FAIL: the vector does not serialize.\n");
    vector_destroy(vector_object);
    return EXIT_FAILURE;
  }
  // Print the vector and its text.
  printf("Serialized Vector String: %s \n", vector_string);
  vector_print(vector_object);
  // Clear the used memory.
  allocator_free(vector_string);
  vector_destroy(vector_object);
  // Return success response.
  return EXIT_SUCCESS;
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
static int vector_unserialize_tests(void) {
  printf("------------ Vector Un-Serialize Tests. ------------\n");
  // Define the vector string representation.
  char vector_string[] = "[\"0.0000000000045\",\"320.2519111111193\"]";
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
  char malformed_strings[][MALFORMED_INPUT_WIDTH] = {"[]", "null", "{\"a\":1}", "[null]"};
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
  if (destination == NULL) {
    printf("FAIL: the destination is not created.\n");
    json_destroy(parent);
    return EXIT_FAILURE;
  }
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
 * Tests that a saved vector reads back the same, value for value.
 *
 * Every value of the table travels through serialize and unserialize, and
 * comes back equal with ==, down to the last digit; -0.0 comes back with
 * its sign too.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_round_trip_tests(void) {
  printf("------------ Vector Round Trip Tests. ------------\n");
  const int row_count = sizeof round_trip_rows / sizeof round_trip_rows[0];
  // One vector holds every value, so the capacity and the order travel too.
  struct vector *source = vector_create(row_count);
  if (source == NULL) {
    printf("FAIL: the source vector is not created.\n");
    return EXIT_FAILURE;
  }
  for (int i = 0; i < row_count; i++) {
    // The vector has as many positions as the table has rows.
    (void)vector_set(source, i, round_trip_rows[i].value);
  }
  // Serialize the vector, then unserialize the text.
  char *text = vector_serialize(source);
  vector_destroy(source);
  if (text == NULL) {
    printf("FAIL: the vector does not serialize.\n");
    return EXIT_FAILURE;
  }
  struct vector *restored = vector_unserialize(text);
  allocator_free(text);
  if (restored == NULL) {
    printf("FAIL: the serialized vector does not unserialize.\n");
    return EXIT_FAILURE;
  }
  // Compare every value with ==, and the sign of -0.0.
  int status = EXIT_SUCCESS;
  for (int i = 0; i < row_count; i++) {
    double expected = round_trip_rows[i].value;
    double *value = vector_get(restored, i);
    if (value == NULL || *value != expected) {
      printf("FAIL: %s does not read back exactly.\n", round_trip_rows[i].name);
      status = EXIT_FAILURE;
    } else if (round_trip_rows[i].sign_matters == 1 && signbit(*value) != signbit(expected)) {
      printf("FAIL: %s does not read back with its sign.\n", round_trip_rows[i].name);
      status = EXIT_FAILURE;
    } else {
      // The value came back as it was.
    }
  }
  vector_destroy(restored);
  return status;
}

/**
 * Tests that a hand-written JSON array of numbers reads as numbers.
 *
 * A decoded JSON number holds a double, not a string; reading it as a
 * string gave 0 for every element.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_number_tests(void) {
  printf("------------ Vector Un-Serialize Number Tests. ------------\n");
  char numbers_text[] = "[1,2]";
  struct vector *vector_object = vector_unserialize(numbers_text);
  if (vector_object == NULL) {
    printf("FAIL: %s gives no vector.\n", numbers_text);
    return EXIT_FAILURE;
  }
  const double expected_values[] = {1.0, 2.0};
  int status = EXIT_SUCCESS;
  for (int i = 0; i < 2; i++) {
    double *value = vector_get(vector_object, i);
    if (value == NULL || *value != expected_values[i]) {
      printf("FAIL: %s does not read %d as a number.\n", numbers_text, i);
      status = EXIT_FAILURE;
    }
  }
  vector_destroy(vector_object);
  return status;
}

/**
 * Tests that a file written by version 1 still loads.
 *
 * Version 1 wrote the numbers as strings with 13 decimals; the README's
 * example is the text this test reads, and it must give the same values.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_v1_file_tests(void) {
  printf("------------ Vector Un-Serialize v1 File Tests. ------------\n");
  char vector_string[] = "[\"0.0000000000045\",\"320.2519111111193\"]";
  struct vector *vector_object = vector_unserialize(vector_string);
  if (vector_object == NULL) {
    printf("FAIL: the v1 file gives no vector.\n");
    return EXIT_FAILURE;
  }
  const double expected_values[] = {0.0000000000045, 320.2519111111193};
  int status = EXIT_SUCCESS;
  for (int i = 0; i < 2; i++) {
    double *value = vector_get(vector_object, i);
    if (value == NULL || *value != expected_values[i]) {
      printf("FAIL: the v1 file does not read %d as version 1 wrote it.\n", i);
      status = EXIT_FAILURE;
    }
  }
  vector_destroy(vector_object);
  return status;
}

/**
 * Tests that a member which is not a number fails the whole call.
 *
 * One row per rule: the input must give NULL, not a vector of wrong
 * values. The rows that the old reader walked off the end of come last,
 * so the run shows every other refusal first.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_refusal_tests(void) {
  printf("------------ Vector Un-Serialize Refusal Tests. ------------\n");
  static struct refusal_row {
    char text[REFUSAL_INPUT_WIDTH];
    const char *rule;
  } rows[] = {
    {"[null]", "a null member"},
    {"[true]", "a boolean member"},
    {"[[1]]", "an array nested where a number belongs"},
    {"[{}]", "an object nested where a number belongs"},
    {"[\"\"]", "an empty string member"},
    {"[\"abc\"]", "a string that is not a number"},
    {"[\"12abc\"]", "a partly numeric string member"},
    {"[\" 1.5\"]", "a string with a space before the number"},
    {"[\"1.5 \"]", "a string with a space after the number"},
    {"[\"nan\"]", "a non-finite value written as a string"},
    {"[\"inf\"]", "a non-finite value written as an infinity"},
    {"[\"1e999\"]", "a string that overflows a double"},
  };
  const int row_count = sizeof rows / sizeof rows[0];
  int status = EXIT_SUCCESS;
  for (int i = 0; i < row_count; i++) {
    struct vector *vector_object = vector_unserialize(rows[i].text);
    if (vector_object != NULL) {
      printf("FAIL: %s (%s) gives a vector, expected NULL.\n", rows[i].rule, rows[i].text);
      vector_destroy(vector_object);
      status = EXIT_FAILURE;
    }
  }
  return status;
}

/**
 * Checks that an array holding the given member gives no vector.
 *
 * @param const char *case_name
 *   What is wrong with the member, for the failure message.
 * @param struct json *member
 *   The member. The array takes it, and is destroyed here.
 *
 * @return int
 *   Returns EXIT_SUCCESS when the array is refused, EXIT_FAILURE otherwise.
 */
static int check_member_is_refused(const char *case_name, struct json *member) {
  struct json *members = json_array();
  if (members == NULL || member == NULL) {
    printf("FAIL: %s: the array is not created.\n", case_name);
    json_destroy(members);
    json_destroy(member);
    return EXIT_FAILURE;
  }
  json_push(members, member);
  struct vector *vector_object = vector_unserialize_from_json_object(members);
  json_destroy(members);
  if (vector_object != NULL) {
    printf("FAIL: %s gives a vector, expected NULL.\n", case_name);
    vector_destroy(vector_object);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Tests the members that only a tree built in memory can hold.
 *
 * A decoded text has no number that is a NaN or an infinity, and no number
 * or string without a value.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_built_tree_tests(void) {
  printf("------------ Vector Un-Serialize Built Tree Tests. ------------\n");
  struct json *not_a_number = json_number(1.0);
  struct json *infinite = json_number(1.0);
  struct json *empty_number = json_number(1.0);
  struct json *empty_string = json_string("1");
  if (not_a_number != NULL) {
    *(double *)not_a_number->value = NAN;
  }
  if (infinite != NULL) {
    *(double *)infinite->value = INFINITY;
  }
  if (empty_number != NULL) {
    allocator_free(empty_number->value);
    empty_number->value = NULL;
  }
  if (empty_string != NULL) {
    allocator_free(empty_string->value);
    empty_string->value = NULL;
  }
  // Every check runs: each one destroys its member.
  int failures = check_member_is_refused("a number that is a NaN", not_a_number);
  failures += check_member_is_refused("a number that is an infinity", infinite);
  failures += check_member_is_refused("a number without a value", empty_number);
  failures += check_member_is_refused("a string without a value", empty_string);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Tests that a non-finite element cannot be written.
 *
 * JSON has no NaN or infinity (RFC 8259, section 6): no serialize entry
 * point may return text or a tree for a vector holding one.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_serialize_non_finite_tests(void) {
  printf("------------ Vector Serialize Non-Finite Tests. ------------\n");
  static const struct non_finite_row {
    double value;
    const char *name;
  } rows[] = {
    {NAN, "NaN"},
    {INFINITY, "an infinity"},
    {-INFINITY, "a negative infinity"},
  };
  const int row_count = sizeof rows / sizeof rows[0];
  int status = EXIT_SUCCESS;
  for (int i = 0; i < row_count; i++) {
    struct vector *object = vector_create(2);
    if (object == NULL) {
      printf("FAIL: the vector is not created.\n");
      return EXIT_FAILURE;
    }
    // Both positions are inside the vector, so no call can fail.
    (void)vector_set(object, 0, 1.0);
    (void)vector_set(object, 1, rows[i].value);
    // The plain text.
    char *text = vector_serialize(object);
    if (text != NULL) {
      printf("FAIL: %s serializes to text, expected NULL.\n", rows[i].name);
      allocator_free(text);
      status = EXIT_FAILURE;
    }
    // The JSON tree.
    struct json *jobject = vector_serialize_to_json(object);
    if (jobject != NULL) {
      printf("FAIL: %s serializes to a JSON tree, expected NULL.\n", rows[i].name);
      json_destroy(jobject);
      status = EXIT_FAILURE;
    }
    // The keyed JSON object.
    struct json *keyed = vector_serialize_to_json_object("vector", object);
    if (keyed != NULL) {
      printf("FAIL: %s serializes to a keyed JSON object, expected NULL.\n", rows[i].name);
      json_destroy(keyed);
      status = EXIT_FAILURE;
    }
    vector_destroy(object);
  }
  return status;
}

/**
 * Tests that an array with more members than INT_MAX gives NULL.
 *
 * One member that names itself as the next one stands for them: such an array
 * never ends, and takes no memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int vector_unserialize_too_many_members_tests(void) {
  printf("------------ Vector Too Many Members Tests. ------------\n");
  // The Valgrind job sets UNDER_VALGRIND. Two billion steps take minutes there.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("Skipped under Valgrind, where it takes minutes.\n");
    return EXIT_SUCCESS;
  }
  struct json member = {.type = JSON_NUMBER};
  member.next = &member;
  struct json endless_array = {.type = JSON_ARRAY, .value = &member};
  struct vector *vector_object = vector_unserialize_from_json_object(&endless_array);
  if (vector_object != NULL) {
    printf("FAIL: an array without an end gives a vector, expected NULL.\n");
    vector_destroy(vector_object);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int vector_serializer_tests(void) {
  if (vector_unserialize_too_many_members_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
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
  if (vector_round_trip_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_unserialize_number_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_unserialize_v1_file_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_unserialize_refusal_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_unserialize_built_tree_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (vector_serialize_non_finite_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

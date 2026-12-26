#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "check_number.h"
#include "vector_serializer_unit_tests.h"

/**
 * Room for the name of a check: its text, and a text of JSON.
 */
#define NAME_SIZE 160

/**
 * The values a round trip must keep exactly, with their names.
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
} round_trip_rows[] = {
  {0.1, "0.1 comes back"},
  {1.0 / 3.0, "1.0/3.0 comes back"},
  {1e-14, "1e-14 comes back"},
  {1e300, "1e300 comes back"},
  {DBL_MIN, "DBL_MIN comes back"},
  {DBL_TRUE_MIN, "DBL_TRUE_MIN, a subnormal, comes back"},
  {DBL_MAX, "DBL_MAX comes back"},
  {-0.0, "-0.0 comes back with its sign"},
  {1234567890123456789.0, "a large integer comes back"},
};

/**
 * Tests the serialization of a vector.
 *
 * This function creates a vector with a given capacity, fills it with values,
 * serializes the vector to a string, prints the serialized string and the vector,
 * and then cleans up the allocated memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_serialize_tests(void) {
  printf("------------ Vector Serialize Tests. ------------\n");
  // Create a vector of two elements.
  int capacity = 2;
  struct vector *vector_object = vector_create(capacity);
  if (vector_object == NULL) {
    return unit_test_report("vector_create()", 0, "the vector is not created");
  }
  // Fill in the vector. Both positions are inside it, so no call can fail.
  (void)vector_set(vector_object, 0, 0.0000000000045);
  (void)vector_set(vector_object, 1, 320.2519111111193);
  // Serialize the vector.
  char *vector_string = vector_serialize(vector_object);
  if (vector_string == NULL) {
    vector_destroy(vector_object);
    return unit_test_report("vector_serialize()", 0, "a vector gives a text");
  }
  // Print the vector and its text.
  printf("Serialized Vector String: %s \n", vector_string);
  vector_print(vector_object);
  // Clear the used memory.
  allocator_free(vector_string);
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
 *   The number of checks that failed.
 */
static int vector_unserialize_tests(void) {
  printf("------------ Vector Un-Serialize Tests. ------------\n");
  // Define the vector string representation.
  const char vector_string[] = "[\"0.0000000000045\",\"320.2519111111193\"]";
  // Unserialize the vector string
  struct vector *vector_object = vector_unserialize(vector_string);
  if (vector_object == NULL) {
    return unit_test_report("vector_unserialize()", 0, "a text gives a vector");
  }
  printf("Vector String: %s.\n", vector_string);
  // Print the vector.
  printf("Unserialized ");
  vector_print(vector_object);
  // Clear the used memory.
  vector_destroy(vector_object);
  return 0;
}

/**
 * Tests that malformed JSON gives NULL.
 *
 * vector_unserialize() owns the object it decodes, and frees it once. A second free
 * aborts the process.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_unserialize_malformed_tests(void) {
  printf("------------ Vector Malformed Un-Serialize Tests. ------------\n");
  const char *const malformed_strings[] = {"[]", "null", "{\"a\":1}", "[null]"};
  const int string_count = sizeof malformed_strings / sizeof malformed_strings[0];
  int failures = 0;
  for (int i = 0; i < string_count; i++) {
    struct vector *vector_object = vector_unserialize(malformed_strings[i]);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s gives no vector", malformed_strings[i]);
    failures += unit_test_report("vector_unserialize()", vector_object == NULL, name);
    vector_destroy(vector_object);
  }
  return failures;
}

/**
 * Checks that a vector holds the 2 values of the child tests.
 *
 * @param const char *subject
 *   The function that gave the vector.
 * @param struct vector *object
 *   The vector, or NULL.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_vector_values(const char *subject, struct vector *object) {
  const double expected_values[] = {1.5, 2.5};
  int failures = 0;
  for (int i = 0; i < 2; i++) {
    double *value = vector_get(object, i);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "value %d of the vector", i);
    failures += check_number(subject, name, value, expected_values[i]);
  }
  return failures;
}

/**
 * Tests the functions that read a vector from a key of a JSON object.
 *
 * The vector's array belongs to that object, which its caller frees once, here at
 * the end. The array that can't be read comes first, so a function that frees it
 * breaks the reads after it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_from_json_object_tests(void) {
  printf("------------ Vector From JSON Object Tests. ------------\n");
  struct json *parent = json_decode("{\"bad\":[null],\"good\":[\"1.5\",\"2.5\"]}");
  if (parent == NULL) {
    return unit_test_report("json_decode()", 0, "the JSON object isn't decoded");
  }
  // A value that no case expects: a write that is skipped or added to shows.
  struct vector *destination = vector_create_with_value(2, 99.0);
  if (destination == NULL) {
    json_destroy(parent);
    return unit_test_report("vector_create()", 0, "the destination is not created");
  }
  int failures = 0;

  // The array without numbers gives nothing, and the destination stays.
  struct vector *bad_vector = vector_get_and_unserialize_from_json_object("bad", parent);
  int bad_status = vector_set_from_json_object(destination, "bad", parent);
  failures += unit_test_report("vector_get_and_unserialize_from_json_object()", bad_vector == NULL, "an array without numbers gives no vector");
  failures += unit_test_report("vector_set_from_json_object()", bad_status == 1, "an array without numbers is refused");

  // The other one gives its values, in a new vector and in the destination.
  struct vector *good_vector = vector_get_and_unserialize_from_json_object("good", parent);
  int good_status = vector_set_from_json_object(destination, "good", parent);
  failures += check_vector_values("vector_get_and_unserialize_from_json_object()", good_vector);
  failures += unit_test_report("vector_set_from_json_object()", good_status == 0, "an array with numbers is read");
  failures += check_vector_values("vector_set_from_json_object()", destination);

  vector_destroy(bad_vector);
  vector_destroy(good_vector);
  vector_destroy(destination);
  json_destroy(parent);
  return failures;
}

/**
 * Tests that a saved vector reads back the same, value for value.
 *
 * Every value of the table travels through serialize and unserialize, and
 * comes back equal, down to the last digit; -0.0 comes back with
 * its sign too.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_round_trip_tests(void) {
  printf("------------ Vector Round Trip Tests. ------------\n");
  const int row_count = sizeof round_trip_rows / sizeof round_trip_rows[0];
  // One vector holds every value, so the capacity and the order travel too.
  struct vector *source = vector_create(row_count);
  if (source == NULL) {
    return unit_test_report("vector_create()", 0, "the source vector is not created");
  }
  for (int i = 0; i < row_count; i++) {
    // The vector has as many positions as the table has rows.
    (void)vector_set(source, i, round_trip_rows[i].value);
  }
  // Serialize the vector, then unserialize the text.
  char *text = vector_serialize(source);
  vector_destroy(source);
  if (text == NULL) {
    return unit_test_report("vector_serialize()", 0, "the values of the round trip give a text");
  }
  struct vector *restored = vector_unserialize(text);
  allocator_free(text);
  if (restored == NULL) {
    return unit_test_report("vector_unserialize()", 0, "the text of a vector gives a vector");
  }
  // Compare every value to its last digit, and the sign of -0.0.
  int failures = 0;
  for (int i = 0; i < row_count; i++) {
    double *value = vector_get(restored, i);
    failures += check_number("vector_unserialize()", round_trip_rows[i].name, value, round_trip_rows[i].value);
  }
  vector_destroy(restored);
  return failures;
}

/**
 * Tests that a hand-written JSON array of numbers reads as numbers.
 *
 * A decoded JSON number holds a double, not a string; reading it as a
 * string gave 0 for every element.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_unserialize_number_tests(void) {
  printf("------------ Vector Un-Serialize Number Tests. ------------\n");
  const char numbers_text[] = "[1,2]";
  struct vector *vector_object = vector_unserialize(numbers_text);
  if (vector_object == NULL) {
    return unit_test_report("vector_unserialize()", 0, "numbers give a vector");
  }
  const double expected_values[] = {1.0, 2.0};
  int failures = 0;
  for (int i = 0; i < 2; i++) {
    double *value = vector_get(vector_object, i);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s reads value %d as a number", numbers_text, i);
    failures += check_number("vector_unserialize()", name, value, expected_values[i]);
  }
  vector_destroy(vector_object);
  return failures;
}

/**
 * Tests that a file written by version 1 still loads.
 *
 * Version 1 wrote the numbers as strings with 13 decimals; the README's
 * example is the text this test reads, and it must give the same values.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_unserialize_v1_file_tests(void) {
  printf("------------ Vector Un-Serialize v1 File Tests. ------------\n");
  const char vector_string[] = "[\"0.0000000000045\",\"320.2519111111193\"]";
  struct vector *vector_object = vector_unserialize(vector_string);
  if (vector_object == NULL) {
    return unit_test_report("vector_unserialize()", 0, "a file of version 1 gives a vector");
  }
  const double expected_values[] = {0.0000000000045, 320.2519111111193};
  int failures = 0;
  for (int i = 0; i < 2; i++) {
    double *value = vector_get(vector_object, i);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "value %d of a file of version 1", i);
    failures += check_number("vector_unserialize()", name, value, expected_values[i]);
  }
  vector_destroy(vector_object);
  return failures;
}

/**
 * Tests that a member which is not a number fails the whole call.
 *
 * One row per rule: the input must give NULL, not a vector of wrong
 * values. The rows that the old reader walked off the end of come last,
 * so the run shows every other refusal first.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_unserialize_refusal_tests(void) {
  printf("------------ Vector Un-Serialize Refusal Tests. ------------\n");
  static const struct refusal_row {
    const char *text;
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
  int failures = 0;
  for (int i = 0; i < row_count; i++) {
    struct vector *vector_object = vector_unserialize(rows[i].text);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s gives no vector: %s", rows[i].text, rows[i].rule);
    failures += unit_test_report("vector_unserialize()", vector_object == NULL, name);
    vector_destroy(vector_object);
  }
  return failures;
}

/**
 * Checks that an array holding the given member gives no vector.
 *
 * @param const char *case_name
 *   What is wrong with the member, for the name of the check.
 * @param struct json *member
 *   The member. The array takes it, and is destroyed here.
 *
 * @return int
 *   0 when the array is refused, otherwise 1.
 */
static int check_member_is_refused(const char *case_name, struct json *member) {
  struct json *members = json_array();
  if (members == NULL || member == NULL) {
    json_destroy(members);
    json_destroy(member);
    return unit_test_report("json_array()", 0, case_name);
  }
  json_push(members, member);
  struct vector *vector_object = vector_unserialize_from_json_object(members);
  json_destroy(members);
  const int is_refused = (vector_object == NULL);
  vector_destroy(vector_object);
  return unit_test_report("vector_unserialize_from_json_object()", is_refused, case_name);
}

/**
 * Tests the members that only a tree built in memory can hold.
 *
 * A decoded text has no number that is a NaN or an infinity, and no number
 * or string without a value.
 *
 * @return int
 *   The number of checks that failed.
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
  int failures = check_member_is_refused("a number that is a NaN is refused", not_a_number);
  failures += check_member_is_refused("a number that is an infinity is refused", infinite);
  failures += check_member_is_refused("a number without a value is refused", empty_number);
  failures += check_member_is_refused("a string without a value is refused", empty_string);
  return failures;
}

/**
 * Tests that a non-finite element cannot be written.
 *
 * JSON has no NaN or infinity (RFC 8259, section 6): no serialize entry
 * point may return text or a tree for a vector holding one.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_serialize_non_finite_tests(void) {
  printf("------------ Vector Serialize Non-Finite Tests. ------------\n");
  static const struct non_finite_row {
    double value;
    const char *name;
  } rows[] = {
    {NAN, "NaN is refused"},
    {INFINITY, "an infinity is refused"},
    {-INFINITY, "a negative infinity is refused"},
  };
  const int row_count = sizeof rows / sizeof rows[0];
  int failures = 0;
  for (int i = 0; i < row_count; i++) {
    struct vector *object = vector_create(2);
    if (object == NULL) {
      return unit_test_report("vector_create()", 0, "the vector is not created");
    }
    // Both positions are inside the vector, so no call can fail.
    (void)vector_set(object, 0, 1.0);
    (void)vector_set(object, 1, rows[i].value);
    // The plain text.
    char *text = vector_serialize(object);
    failures += unit_test_report("vector_serialize()", text == NULL, rows[i].name);
    allocator_free(text);
    // The JSON tree.
    struct json *jobject = vector_serialize_to_json(object);
    failures += unit_test_report("vector_serialize_to_json()", jobject == NULL, rows[i].name);
    json_destroy(jobject);
    // The keyed JSON object.
    struct json *keyed = vector_serialize_to_json_object("vector", object);
    failures += unit_test_report("vector_serialize_to_json_object()", keyed == NULL, rows[i].name);
    json_destroy(keyed);
    vector_destroy(object);
  }
  return failures;
}

/**
 * Tests that an array with more members than INT_MAX gives NULL.
 *
 * One member that names itself as the next one stands for them: such an array
 * never ends, and takes no memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_unserialize_too_many_members_tests(void) {
  printf("------------ Vector Too Many Members Tests. ------------\n");
  // The Valgrind job sets UNDER_VALGRIND. Two billion steps take minutes there.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("Skipped under Valgrind, where it takes minutes.\n");
    return 0;
  }
  struct json member = {.type = JSON_NUMBER};
  member.next = &member;
  struct json endless_array = {.type = JSON_ARRAY, .value = &member};
  struct vector *vector_object = vector_unserialize_from_json_object(&endless_array);
  const int is_refused = (vector_object == NULL);
  vector_destroy(vector_object);
  return unit_test_report("vector_unserialize_from_json_object()", is_refused, "an array without an end is refused");
}

/**
 * Tests that the vector writers take a pointer to const.
 *
 * Each writer is called with a pointer to const, and gives the same text as
 * a mutable call would. Without the const in the parameter, the call loses
 * const and the build refuses it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int vector_serialize_const_tests(void) {
  printf("------------ Vector Serialize Const Tests. ------------\n");
  // Create a vector of two values.
  struct vector *mutable_object = vector_create(2);
  if (mutable_object == NULL) {
    return unit_test_report("vector_create()", 0, "the vector is not created");
  }
  // Both positions are inside the vector, so no call can fail.
  (void)vector_set(mutable_object, 0, 1.5);
  (void)vector_set(mutable_object, 1, 2.5);
  // Only the const pointer is passed to the writers.
  const struct vector *object = mutable_object;
  int failures = 0;
  // The plain text.
  char *text = vector_serialize(object);
  int text_is_right = text != NULL && strcmp(text, "[1.5,2.5]") == 0;
  failures += unit_test_report("vector_serialize()", text_is_right, "a const vector gives its text");
  allocator_free(text);
  // The JSON tree, checked as its text.
  struct json *jobject = vector_serialize_to_json(object);
  char *json_text = NULL;
  if (jobject != NULL) {
    json_text = json_encode(jobject);
  }
  int json_is_right = json_text != NULL && strcmp(json_text, "[1.5,2.5]") == 0;
  failures += unit_test_report("vector_serialize_to_json()", json_is_right, "a const vector gives its JSON");
  allocator_free(json_text);
  json_destroy(jobject);
  // The keyed JSON object, checked as its text.
  struct json *keyed = vector_serialize_to_json_object("vector", object);
  char *keyed_text = NULL;
  if (keyed != NULL) {
    keyed_text = json_encode(keyed);
  }
  int keyed_is_right = keyed_text != NULL && strcmp(keyed_text, "{\"vector\":[1.5,2.5]}") == 0;
  failures += unit_test_report("vector_serialize_to_json_object()", keyed_is_right, "a const vector gives its JSON object");
  allocator_free(keyed_text);
  json_destroy(keyed);
  vector_destroy(mutable_object);
  return failures;
}

/** {@inheritdoc} */
int vector_serializer_tests(void) {
  int failures = 0;
  failures += vector_unserialize_too_many_members_tests();
  failures += vector_serialize_tests();
  failures += vector_unserialize_tests();
  failures += vector_unserialize_malformed_tests();
  failures += vector_from_json_object_tests();
  failures += vector_round_trip_tests();
  failures += vector_unserialize_number_tests();
  failures += vector_unserialize_v1_file_tests();
  failures += vector_unserialize_refusal_tests();
  failures += vector_unserialize_built_tree_tests();
  failures += vector_serialize_non_finite_tests();
  failures += vector_serialize_const_tests();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

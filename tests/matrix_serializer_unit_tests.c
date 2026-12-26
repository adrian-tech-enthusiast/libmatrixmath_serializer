#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "check_number.h"
#include "matrix_serializer_unit_tests.h"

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
 * Tests the serialization of a matrix.
 *
 * This function creates a matrix with a given capacity, fills it with values,
 * serializes the matrix to a string, prints the serialized string and the matrix,
 * and then cleans up the allocated memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_serialize_tests(void) {
  printf("------------ Matrix Serialize Tests. ------------\n");
  // Create a matrix of 2 x 2 elements.
  const double values[] = {0.0000000000045, 320.2519111111193, 4.634254238956, 83.5793259741265};
  struct matrix *matrix_object = matrix_from_array(values, 2, 2);
  if (matrix_object == NULL) {
    return unit_test_report("matrix_create()", 0, "the matrix is not created");
  }
  // Serialize the matrix.
  char *matrix_string = matrix_serialize(matrix_object);
  if (matrix_string == NULL) {
    matrix_destroy(matrix_object);
    return unit_test_report("matrix_serialize()", 0, "a matrix gives a text");
  }
  // Print the matrix object and the serialized matrix string.
  printf("Serialized Matrix String: %s \n", matrix_string);
  matrix_print(matrix_object);
  // Clear the used memory.
  matrix_destroy(matrix_object);
  allocator_free(matrix_string);
  // Return success response.
  return 0;
}

/**
 * Tests the deserialization of a matrix.
 *
 * This function defines a serialized matrix string, deserializes it to a matrix,
 * prints the original string and the resulting matrix, and then cleans up the allocated memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_unserialize_tests(void) {
  printf("------------ Matrix Un-Serialize Tests. ------------\n");
  // Define the matrix string representation.
  const char matrix_string[] = "[[\"0.0000000000045\",\"320.2519111111193\"],[\"4.634254238956\",\"83.5793259741265\"]]";
  // Unserialize the matrix string.
  struct matrix *matrix_object = matrix_unserialize(matrix_string);
  if (matrix_object == NULL) {
    return unit_test_report("matrix_unserialize()", 0, "a text gives a matrix");
  }
  // Print the matrix string and the unserialized matrix.
  printf("Matrix String: %s.\n", matrix_string);
  printf("Unserialized ");
  matrix_print(matrix_object);
  // Clear the used memory.
  matrix_destroy(matrix_object);
  return 0;
}

/**
 * Tests that malformed JSON gives NULL.
 *
 * matrix_unserialize() owns the object it decodes, and frees it once. A second free
 * aborts the process.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_unserialize_malformed_tests(void) {
  printf("------------ Matrix Malformed Un-Serialize Tests. ------------\n");
  const char *const malformed_strings[] = {"[]", "null", "{\"a\":1}", "[null]", "[[null]]"};
  const int string_count = sizeof malformed_strings / sizeof malformed_strings[0];
  int failures = 0;
  for (int i = 0; i < string_count; i++) {
    struct matrix *matrix_object = matrix_unserialize(malformed_strings[i]);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s gives no matrix", malformed_strings[i]);
    failures += unit_test_report("matrix_unserialize()", matrix_object == NULL, name);
    matrix_destroy(matrix_object);
  }
  return failures;
}

/**
 * Checks that a matrix holds the 4 values of the child tests.
 *
 * @param const char *subject
 *   The function that gave the matrix.
 * @param struct matrix *object
 *   The matrix, or NULL.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_matrix_values(const char *subject, struct matrix *object) {
  const double expected_values[] = {1.5, 2.5, 3.5, 4.5};
  const int columns = 2;
  int failures = 0;
  for (int i = 0; i < 4; i++) {
    double *value = matrix_get(object, i / columns, i % columns);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "value %d of the matrix", i);
    failures += check_number(subject, name, value, expected_values[i]);
  }
  return failures;
}

/**
 * Tests the functions that read a matrix from a key of a JSON object.
 *
 * The matrix's array belongs to that object, which its caller frees once, here at
 * the end. The array that can't be read comes first, so a function that frees it
 * breaks the reads after it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_from_json_object_tests(void) {
  printf("------------ Matrix From JSON Object Tests. ------------\n");
  struct json *parent = json_decode("{\"bad\":[[null]],\"good\":[[\"1.5\",\"2.5\"],[\"3.5\",\"4.5\"]]}");
  if (parent == NULL) {
    return unit_test_report("json_decode()", 0, "the JSON object isn't decoded");
  }
  // A value that no case expects: a write that is skipped or added to shows.
  const double earlier_values[] = {99.0, 99.0, 99.0, 99.0};
  struct matrix *destination = matrix_from_array(earlier_values, 2, 2);
  if (destination == NULL) {
    json_destroy(parent);
    return unit_test_report("matrix_create()", 0, "the destination is not created");
  }
  int failures = 0;

  // The array without numbers gives nothing, and the destination stays.
  struct matrix *bad_matrix = matrix_get_and_unserialize_from_json_object("bad", parent);
  int bad_status = matrix_set_from_json_object(destination, "bad", parent);
  failures += unit_test_report("matrix_get_and_unserialize_from_json_object()", bad_matrix == NULL, "an array without numbers gives no matrix");
  failures += unit_test_report("matrix_set_from_json_object()", bad_status == 1, "an array without numbers is refused");

  // The other one gives its values, in a new matrix and in the destination.
  struct matrix *good_matrix = matrix_get_and_unserialize_from_json_object("good", parent);
  int good_status = matrix_set_from_json_object(destination, "good", parent);
  failures += check_matrix_values("matrix_get_and_unserialize_from_json_object()", good_matrix);
  failures += unit_test_report("matrix_set_from_json_object()", good_status == 0, "an array with numbers is read");
  failures += check_matrix_values("matrix_set_from_json_object()", destination);

  matrix_destroy(bad_matrix);
  matrix_destroy(good_matrix);
  matrix_destroy(destination);
  json_destroy(parent);
  return failures;
}

/**
 * Tests the function that reads a matrix from its own JSON array.
 *
 * Every array that is no matrix gives NULL. The caller keeps the array and frees
 * it once, here after the read, so a function that frees it breaks this test.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_from_json_array_tests(void) {
  printf("------------ Matrix From JSON Array Tests. ------------\n");
  int failures = 0;
  struct matrix *no_matrix = matrix_unserialize_from_json_object(NULL);
  failures += unit_test_report("matrix_unserialize_from_json_object()", no_matrix == NULL, "no JSON gives no matrix");
  matrix_destroy(no_matrix);

  // Not an array, no row, a row that isn't one, no column, two widths, no number.
  const char *refused_texts[] = {"7", "[]", "[7]", "[[]]", "[[1,2],[3]]", "[[1,2],[3,true]]"};
  const size_t text_count = sizeof refused_texts / sizeof refused_texts[0];
  for (size_t i = 0; i < text_count; i++) {
    struct json *refused = json_decode(refused_texts[i]);
    struct matrix *unexpected = matrix_unserialize_from_json_object(refused);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s is decoded, and gives no matrix", refused_texts[i]);
    failures += unit_test_report("matrix_unserialize_from_json_object()", refused != NULL && unexpected == NULL, name);
    matrix_destroy(unexpected);
    json_destroy(refused);
  }

  // The same array read twice gives the same values: a read changes nothing.
  struct json *rows = json_decode("[[1.5,2.5],[3.5,4.5]]");
  struct matrix *first_read = matrix_unserialize_from_json_object(rows);
  struct matrix *second_read = matrix_unserialize_from_json_object(rows);
  json_destroy(rows);
  failures += check_matrix_values("matrix_unserialize_from_json_object(), the first read", first_read);
  failures += check_matrix_values("matrix_unserialize_from_json_object(), the second read", second_read);
  matrix_destroy(first_read);
  matrix_destroy(second_read);
  return failures;
}

/**
 * Tests that a saved matrix reads back the same, value for value.
 *
 * Every value of the table travels through serialize and unserialize in a
 * 3-by-3 matrix, and comes back equal, down to the last digit;
 * -0.0 comes back with its sign too.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_round_trip_tests(void) {
  printf("------------ Matrix Round Trip Tests. ------------\n");
  const int row_count = sizeof round_trip_rows / sizeof round_trip_rows[0];
  const int columns = 3;
  const int rows = row_count / columns;
  // One matrix holds every value, row after row, so the shape travels too.
  struct matrix *source = matrix_create(rows, columns);
  if (source == NULL) {
    return unit_test_report("matrix_create()", 0, "the source matrix is not created");
  }
  for (int i = 0; i < row_count; i++) {
    // The matrix has as many positions as the table has rows.
    (void)matrix_set(source, i / columns, i % columns, round_trip_rows[i].value);
  }
  // Serialize the matrix, then unserialize the text.
  char *text = matrix_serialize(source);
  matrix_destroy(source);
  if (text == NULL) {
    return unit_test_report("matrix_serialize()", 0, "the values of the round trip give a text");
  }
  struct matrix *restored = matrix_unserialize(text);
  allocator_free(text);
  if (restored == NULL) {
    return unit_test_report("matrix_unserialize()", 0, "the text of a matrix gives a matrix");
  }
  // Compare every value to its last digit, and the sign of -0.0.
  int failures = 0;
  for (int i = 0; i < row_count; i++) {
    double *value = matrix_get(restored, i / columns, i % columns);
    failures += check_number("matrix_unserialize()", round_trip_rows[i].name, value, round_trip_rows[i].value);
  }
  matrix_destroy(restored);
  return failures;
}

/**
 * Tests that a hand-written JSON matrix of numbers reads as numbers.
 *
 * A decoded JSON number holds a double, not a string; reading it as a
 * string gave 0 for every element. The matrix isn't square, so that rows
 * and columns can't take each other's place.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_unserialize_number_tests(void) {
  printf("------------ Matrix Un-Serialize Number Tests. ------------\n");
  const char numbers_text[] = "[[1,2,3],[4,5,6]]";
  struct matrix *matrix_object = matrix_unserialize(numbers_text);
  if (matrix_object == NULL) {
    return unit_test_report("matrix_unserialize()", 0, "numbers give a matrix");
  }
  const double expected_values[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  const int columns = 3;
  int failures = 0;
  char shape_name[NAME_SIZE];
  snprintf(shape_name, sizeof(shape_name), "%s gives 2 rows and 3 columns (%d and %d)", numbers_text, matrix_object->rows, matrix_object->columns);
  failures += unit_test_report("matrix_unserialize()", matrix_object->rows == 2 && matrix_object->columns == columns, shape_name);
  for (int i = 0; i < 6; i++) {
    double *value = matrix_get(matrix_object, i / columns, i % columns);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s reads value %d as a number", numbers_text, i);
    failures += check_number("matrix_unserialize()", name, value, expected_values[i]);
  }
  matrix_destroy(matrix_object);
  return failures;
}

/**
 * Tests that a file written by version 1 still loads.
 *
 * Version 1 wrote the numbers as strings with 13 decimals; the example
 * below is the text this test reads, and it must give the same values.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_unserialize_v1_file_tests(void) {
  printf("------------ Matrix Un-Serialize v1 File Tests. ------------\n");
  const char matrix_string[] = "[[\"0.0000000000045\",\"320.2519111111193\"],[\"4.634254238956\",\"83.5793259741265\"]]";
  struct matrix *matrix_object = matrix_unserialize(matrix_string);
  if (matrix_object == NULL) {
    return unit_test_report("matrix_unserialize()", 0, "a file of version 1 gives a matrix");
  }
  const double expected_values[] = {0.0000000000045, 320.2519111111193, 4.634254238956, 83.5793259741265};
  const int columns = 2;
  int failures = 0;
  for (int i = 0; i < 4; i++) {
    double *value = matrix_get(matrix_object, i / columns, i % columns);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "value %d of a file of version 1", i);
    failures += check_number("matrix_unserialize()", name, value, expected_values[i]);
  }
  matrix_destroy(matrix_object);
  return failures;
}

/**
 * Tests that a member which is not a number, or rows of different widths,
 * fail the whole call.
 *
 * One row per rule: the input must give NULL, not a matrix of wrong
 * values. The rows the old reader walked off the end of come last, so the
 * run shows every other refusal first.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_unserialize_refusal_tests(void) {
  printf("------------ Matrix Un-Serialize Refusal Tests. ------------\n");
  static const struct refusal_row {
    const char *text;
    const char *rule;
  } rows[] = {
    {"[null]", "a null where a row belongs"},
    {"[[]]", "a row without columns"},
    {"[[null]]", "a null member"},
    {"[[true]]", "a boolean member"},
    {"[[[1]]]", "an array nested where a number belongs"},
    {"[[\"\"]]", "an empty string member"},
    {"[[\"abc\"]]", "a string that is not a number"},
    {"[[\"12abc\"]]", "a partly numeric string member"},
    {"[[\" 1.5\"]]", "a string with a space before the number"},
    {"[[\"1.5 \"]]", "a string with a space after the number"},
    {"[[\"nan\"]]", "a non-finite value written as a string"},
    {"[[\"inf\"]]", "a non-finite value written as an infinity"},
    {"[[\"1e999\"]]", "a string that overflows a double"},
    {"[[\"1\",\"2\"],[\"3\"]]", "a second row that is shorter"},
    {"[[\"1\"],[\"2\",\"3\"]]", "a second row that is longer"},
    {"[[1,2],[]]", "a second row that is empty"},
    {"[\"\"]", "a string where a row belongs"},
    {"[true]", "a boolean where a row belongs"},
    {"[1]", "a number where a row belongs"},
  };
  const int row_count = sizeof rows / sizeof rows[0];
  int failures = 0;
  for (int i = 0; i < row_count; i++) {
    struct matrix *matrix_object = matrix_unserialize(rows[i].text);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s gives no matrix: %s", rows[i].text, rows[i].rule);
    failures += unit_test_report("matrix_unserialize()", matrix_object == NULL, name);
    matrix_destroy(matrix_object);
  }
  return failures;
}

/**
 * Tests that a non-finite element cannot be written.
 *
 * JSON has no NaN or infinity (RFC 8259, section 6): no serialize entry
 * point may return text or a tree for a matrix holding one.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_serialize_non_finite_tests(void) {
  printf("------------ Matrix Serialize Non-Finite Tests. ------------\n");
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
    const double values[] = {1.0, rows[i].value};
    struct matrix *object = matrix_from_array(values, 1, 2);
    if (object == NULL) {
      return unit_test_report("matrix_create()", 0, "the matrix is not created");
    }
    // The plain text.
    char *text = matrix_serialize(object);
    failures += unit_test_report("matrix_serialize()", text == NULL, rows[i].name);
    allocator_free(text);
    // The JSON tree.
    struct json *jobject = matrix_serialize_to_json(object);
    failures += unit_test_report("matrix_serialize_to_json()", jobject == NULL, rows[i].name);
    json_destroy(jobject);
    // The keyed JSON object.
    struct json *keyed = matrix_serialize_to_json_object("matrix", object);
    failures += unit_test_report("matrix_serialize_to_json_object()", keyed == NULL, rows[i].name);
    json_destroy(keyed);
    matrix_destroy(object);
  }
  return failures;
}

/**
 * Tests that more columns or more rows than INT_MAX give NULL.
 *
 * One member that names itself as the next one stands for them: such an array
 * never ends, and takes no memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_unserialize_too_many_members_tests(void) {
  printf("------------ Matrix Too Many Members Tests. ------------\n");
  // The Valgrind job sets UNDER_VALGRIND. Two billion steps take minutes there.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("Skipped under Valgrind, where it takes minutes.\n");
    return 0;
  }
  int failures = 0;

  // One row without an end.
  struct json member = {.type = JSON_NUMBER};
  member.next = &member;
  struct json row = {.type = JSON_ARRAY, .value = &member};
  struct json rows = {.type = JSON_ARRAY, .value = &row};
  struct matrix *endless_row = matrix_unserialize_from_json_object(&rows);
  failures += unit_test_report("matrix_unserialize_from_json_object()", endless_row == NULL, "a row without an end is refused");
  matrix_destroy(endless_row);

  // Rows of one column, without an end.
  member.next = NULL;
  row.next = &row;
  struct matrix *endless_rows = matrix_unserialize_from_json_object(&rows);
  failures += unit_test_report("matrix_unserialize_from_json_object()", endless_rows == NULL, "rows without an end are refused");
  matrix_destroy(endless_rows);
  return failures;
}

/**
 * Tests that the matrix writers take a pointer to const.
 *
 * Each writer is called with a pointer to const, and gives the same text as
 * a mutable call would. Without the const in the parameter, the call loses
 * const and the build refuses it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int matrix_serialize_const_tests(void) {
  printf("------------ Matrix Serialize Const Tests. ------------\n");
  // Create a matrix of two rows of two values.
  const double values[] = {1.5, 2.5, 3.5, 4.5};
  struct matrix *mutable_object = matrix_from_array(values, 2, 2);
  if (mutable_object == NULL) {
    return unit_test_report("matrix_create()", 0, "the matrix is not created");
  }
  // Only the const pointer is passed to the writers.
  const struct matrix *object = mutable_object;
  int failures = 0;
  // The plain text.
  char *text = matrix_serialize(object);
  int text_is_right = text != NULL && strcmp(text, "[[1.5,2.5],[3.5,4.5]]") == 0;
  failures += unit_test_report("matrix_serialize()", text_is_right, "a const matrix gives its text");
  allocator_free(text);
  // The JSON tree, checked as its text.
  struct json *jobject = matrix_serialize_to_json(object);
  char *json_text = NULL;
  if (jobject != NULL) {
    json_text = json_encode(jobject);
  }
  int json_is_right = json_text != NULL && strcmp(json_text, "[[1.5,2.5],[3.5,4.5]]") == 0;
  failures += unit_test_report("matrix_serialize_to_json()", json_is_right, "a const matrix gives its JSON");
  allocator_free(json_text);
  json_destroy(jobject);
  // The keyed JSON object, checked as its text.
  struct json *keyed = matrix_serialize_to_json_object("matrix", object);
  char *keyed_text = NULL;
  if (keyed != NULL) {
    keyed_text = json_encode(keyed);
  }
  int keyed_is_right = keyed_text != NULL && strcmp(keyed_text, "{\"matrix\":[[1.5,2.5],[3.5,4.5]]}") == 0;
  failures += unit_test_report("matrix_serialize_to_json_object()", keyed_is_right, "a const matrix gives its JSON object");
  allocator_free(keyed_text);
  json_destroy(keyed);
  matrix_destroy(mutable_object);
  return failures;
}

/** {@inheritdoc} */
int matrix_serializer_tests(void) {
  int failures = 0;
  failures += matrix_unserialize_too_many_members_tests();
  failures += matrix_serialize_tests();
  failures += matrix_unserialize_tests();
  failures += matrix_unserialize_malformed_tests();
  failures += matrix_from_json_object_tests();
  failures += matrix_from_json_array_tests();
  failures += matrix_round_trip_tests();
  failures += matrix_unserialize_number_tests();
  failures += matrix_unserialize_v1_file_tests();
  failures += matrix_unserialize_refusal_tests();
  failures += matrix_serialize_non_finite_tests();
  failures += matrix_serialize_const_tests();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

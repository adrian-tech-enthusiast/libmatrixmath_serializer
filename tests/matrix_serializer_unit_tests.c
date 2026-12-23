#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <allocator.h>
#include "../include/matrixmath_serializer.h"
#include "matrix_serializer_unit_tests.h"

/**
 * The longest malformed input below is 8 characters; the width is that plus the NUL terminator.
 */
#define MALFORMED_INPUT_WIDTH 9
/**
 * The longest refused input below is 17 characters; the width is that plus the NUL terminator.
 */
#define REFUSAL_INPUT_WIDTH 18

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
 * Tests the serialization of a matrix.
 *
 * This function creates a matrix with a given capacity, fills it with values,
 * serializes the matrix to a string, prints the serialized string and the matrix,
 * and then cleans up the allocated memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_serialize_tests(void) {
  printf("------------ Matrix Serialize Tests. ------------\n");
  // Create a matrix of 2 x 2 elements.
  const double values[] = {0.0000000000045, 320.2519111111193, 4.634254238956, 83.5793259741265};
  struct matrix *matrix_object = matrix_from_array(values, 2, 2);
  if (matrix_object == NULL) {
    printf("FAIL: the matrix is not created.\n");
    return EXIT_FAILURE;
  }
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
  allocator_free(matrix_string);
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
static int matrix_unserialize_tests(void) {
  printf("------------ Matrix Un-Serialize Tests. ------------\n");
  // Define the matrix string representation.
  char matrix_string[] = "[[\"0.0000000000045\",\"320.2519111111193\"],[\"4.634254238956\",\"83.5793259741265\"]]";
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
  char malformed_strings[][MALFORMED_INPUT_WIDTH] = {"[]", "null", "{\"a\":1}", "[null]", "[[null]]"};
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
  const double earlier_values[] = {99.0, 99.0, 99.0, 99.0};
  struct matrix *destination = matrix_from_array(earlier_values, 2, 2);
  if (destination == NULL) {
    printf("FAIL: the destination is not created.\n");
    json_destroy(parent);
    return EXIT_FAILURE;
  }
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
 * Tests the function that reads a matrix from its own JSON array.
 *
 * Every array that is no matrix gives NULL. The caller keeps the array and frees
 * it once, here after the read, so a function that frees it breaks this test.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_from_json_array_tests(void) {
  printf("------------ Matrix From JSON Array Tests. ------------\n");
  int status = EXIT_SUCCESS;
  if (matrix_unserialize_from_json_object(NULL) != NULL) {
    printf("FAIL: no JSON gives a matrix, expected NULL.\n");
    status = EXIT_FAILURE;
  }

  // Not an array, no row, a row that isn't one, no column, two widths, no number.
  const char *refused_texts[] = {"7", "[]", "[7]", "[[]]", "[[1,2],[3]]", "[[1,2],[3,true]]"};
  const size_t text_count = sizeof refused_texts / sizeof refused_texts[0];
  for (size_t i = 0; i < text_count; i++) {
    struct json *refused = json_decode(refused_texts[i]);
    if (refused == NULL) {
      printf("FAIL: %s isn't decoded.\n", refused_texts[i]);
      return EXIT_FAILURE;
    }
    struct matrix *unexpected = matrix_unserialize_from_json_object(refused);
    if (unexpected != NULL) {
      printf("FAIL: %s gives a matrix, expected NULL.\n", refused_texts[i]);
      status = EXIT_FAILURE;
    }
    matrix_destroy(unexpected);
    json_destroy(refused);
  }

  // The same array read twice gives the same values: a read changes nothing.
  struct json *rows = json_decode("[[1.5,2.5],[3.5,4.5]]");
  struct matrix *first_read = matrix_unserialize_from_json_object(rows);
  struct matrix *second_read = matrix_unserialize_from_json_object(rows);
  json_destroy(rows);
  int first_status = check_matrix_values("the first read", first_read);
  int second_status = check_matrix_values("the second read", second_read);
  if (first_status != EXIT_SUCCESS || second_status != EXIT_SUCCESS) {
    status = EXIT_FAILURE;
  }
  matrix_destroy(first_read);
  matrix_destroy(second_read);
  return status;
}

/**
 * Tests that a saved matrix reads back the same, value for value.
 *
 * Every value of the table travels through serialize and unserialize in a
 * 3-by-3 matrix, and comes back equal with ==, down to the last digit;
 * -0.0 comes back with its sign too.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_round_trip_tests(void) {
  printf("------------ Matrix Round Trip Tests. ------------\n");
  const int row_count = sizeof round_trip_rows / sizeof round_trip_rows[0];
  const int columns = 3;
  const int rows = row_count / columns;
  // One matrix holds every value, row after row, so the shape travels too.
  struct matrix *source = matrix_create(rows, columns);
  if (source == NULL) {
    printf("FAIL: the source matrix is not created.\n");
    return EXIT_FAILURE;
  }
  for (int i = 0; i < row_count; i++) {
    // The matrix has as many positions as the table has rows.
    (void)matrix_set(source, i / columns, i % columns, round_trip_rows[i].value);
  }
  // Serialize the matrix, then unserialize the text.
  char *text = matrix_serialize(source);
  matrix_destroy(source);
  if (text == NULL) {
    printf("FAIL: the matrix does not serialize.\n");
    return EXIT_FAILURE;
  }
  struct matrix *restored = matrix_unserialize(text);
  allocator_free(text);
  if (restored == NULL) {
    printf("FAIL: the serialized matrix does not unserialize.\n");
    return EXIT_FAILURE;
  }
  // Compare every value with ==, and the sign of -0.0.
  int status = EXIT_SUCCESS;
  for (int i = 0; i < row_count; i++) {
    double expected = round_trip_rows[i].value;
    double *value = matrix_get(restored, i / columns, i % columns);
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
  matrix_destroy(restored);
  return status;
}

/**
 * Tests that a hand-written JSON matrix of numbers reads as numbers.
 *
 * A decoded JSON number holds a double, not a string; reading it as a
 * string gave 0 for every element. The matrix isn't square, so that rows
 * and columns can't take each other's place.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_number_tests(void) {
  printf("------------ Matrix Un-Serialize Number Tests. ------------\n");
  char numbers_text[] = "[[1,2,3],[4,5,6]]";
  struct matrix *matrix_object = matrix_unserialize(numbers_text);
  if (matrix_object == NULL) {
    printf("FAIL: %s gives no matrix.\n", numbers_text);
    return EXIT_FAILURE;
  }
  const double expected_values[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  const int columns = 3;
  int status = EXIT_SUCCESS;
  if (matrix_object->rows != 2 || matrix_object->columns != columns) {
    printf("FAIL: %s gives %d rows and %d columns.\n", numbers_text, matrix_object->rows, matrix_object->columns);
    status = EXIT_FAILURE;
  }
  for (int i = 0; i < 6; i++) {
    double *value = matrix_get(matrix_object, i / columns, i % columns);
    if (value == NULL || *value != expected_values[i]) {
      printf("FAIL: %s does not read %d as a number.\n", numbers_text, i);
      status = EXIT_FAILURE;
    }
  }
  matrix_destroy(matrix_object);
  return status;
}

/**
 * Tests that a file written by version 1 still loads.
 *
 * Version 1 wrote the numbers as strings with 13 decimals; the example
 * below is the text this test reads, and it must give the same values.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_v1_file_tests(void) {
  printf("------------ Matrix Un-Serialize v1 File Tests. ------------\n");
  char matrix_string[] = "[[\"0.0000000000045\",\"320.2519111111193\"],[\"4.634254238956\",\"83.5793259741265\"]]";
  struct matrix *matrix_object = matrix_unserialize(matrix_string);
  if (matrix_object == NULL) {
    printf("FAIL: the v1 file gives no matrix.\n");
    return EXIT_FAILURE;
  }
  const double expected_values[] = {0.0000000000045, 320.2519111111193, 4.634254238956, 83.5793259741265};
  const int columns = 2;
  int status = EXIT_SUCCESS;
  for (int i = 0; i < 4; i++) {
    double *value = matrix_get(matrix_object, i / columns, i % columns);
    if (value == NULL || *value != expected_values[i]) {
      printf("FAIL: the v1 file does not read %d as version 1 wrote it.\n", i);
      status = EXIT_FAILURE;
    }
  }
  matrix_destroy(matrix_object);
  return status;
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
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_refusal_tests(void) {
  printf("------------ Matrix Un-Serialize Refusal Tests. ------------\n");
  static struct refusal_row {
    char text[REFUSAL_INPUT_WIDTH];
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
  int status = EXIT_SUCCESS;
  for (int i = 0; i < row_count; i++) {
    struct matrix *matrix_object = matrix_unserialize(rows[i].text);
    if (matrix_object != NULL) {
      printf("FAIL: %s (%s) gives a matrix, expected NULL.\n", rows[i].rule, rows[i].text);
      matrix_destroy(matrix_object);
      status = EXIT_FAILURE;
    }
  }
  return status;
}

/**
 * Tests that a non-finite element cannot be written.
 *
 * JSON has no NaN or infinity (RFC 8259, section 6): no serialize entry
 * point may return text or a tree for a matrix holding one.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_serialize_non_finite_tests(void) {
  printf("------------ Matrix Serialize Non-Finite Tests. ------------\n");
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
    const double values[] = {1.0, rows[i].value};
    struct matrix *object = matrix_from_array(values, 1, 2);
    if (object == NULL) {
      printf("FAIL: the matrix is not created.\n");
      return EXIT_FAILURE;
    }
    // The plain text.
    char *text = matrix_serialize(object);
    if (text != NULL) {
      printf("FAIL: %s serializes to text, expected NULL.\n", rows[i].name);
      allocator_free(text);
      status = EXIT_FAILURE;
    }
    // The JSON tree.
    struct json *jobject = matrix_serialize_to_json(object);
    if (jobject != NULL) {
      printf("FAIL: %s serializes to a JSON tree, expected NULL.\n", rows[i].name);
      json_destroy(jobject);
      status = EXIT_FAILURE;
    }
    // The keyed JSON object.
    struct json *keyed = matrix_serialize_to_json_object("matrix", object);
    if (keyed != NULL) {
      printf("FAIL: %s serializes to a keyed JSON object, expected NULL.\n", rows[i].name);
      json_destroy(keyed);
      status = EXIT_FAILURE;
    }
    matrix_destroy(object);
  }
  return status;
}

/**
 * Tests that more columns or more rows than INT_MAX give NULL.
 *
 * One member that names itself as the next one stands for them: such an array
 * never ends, and takes no memory.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
static int matrix_unserialize_too_many_members_tests(void) {
  printf("------------ Matrix Too Many Members Tests. ------------\n");
  // The Valgrind job sets UNDER_VALGRIND. Two billion steps take minutes there.
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("Skipped under Valgrind, where it takes minutes.\n");
    return EXIT_SUCCESS;
  }
  int status = EXIT_SUCCESS;

  // One row without an end.
  struct json member = {.type = JSON_NUMBER};
  member.next = &member;
  struct json row = {.type = JSON_ARRAY, .value = &member};
  struct json rows = {.type = JSON_ARRAY, .value = &row};
  struct matrix *endless_row = matrix_unserialize_from_json_object(&rows);
  if (endless_row != NULL) {
    printf("FAIL: a row without an end gives a matrix, expected NULL.\n");
    status = EXIT_FAILURE;
  }
  matrix_destroy(endless_row);

  // Rows of one column, without an end.
  member.next = NULL;
  row.next = &row;
  struct matrix *endless_rows = matrix_unserialize_from_json_object(&rows);
  if (endless_rows != NULL) {
    printf("FAIL: rows without an end give a matrix, expected NULL.\n");
    status = EXIT_FAILURE;
  }
  matrix_destroy(endless_rows);
  return status;
}

/** {@inheritdoc} */
int matrix_serializer_tests(void) {
  if (matrix_unserialize_too_many_members_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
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
  if (matrix_from_json_array_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_round_trip_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_unserialize_number_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_unserialize_v1_file_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_unserialize_refusal_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (matrix_serialize_non_finite_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

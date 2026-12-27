#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <json.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "../src/json_numbers.h"
#include "refusal_unit_tests.h"

/**
 * The value that a destination holds. A refused read must leave it.
 */
#define DESTINATION_VALUE 99.0

/**
 * Checks a JSON object against the text it must give, and frees it.
 *
 * @param struct json *jobject
 *   The JSON object, or NULL.
 * @param const char *expected_text
 *   The text, or NULL when there must be no object.
 * @param const char *name
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_json(struct json *jobject, const char *expected_text, const char *name) {
  if (expected_text == NULL) {
    int is_missing = (jobject == NULL);
    json_destroy(jobject);
    return unit_test_report("refusals", is_missing, name);
  }
  char *text = NULL;
  if (jobject != NULL) {
    text = json_encode(jobject);
  }
  int is_equal = (text != NULL && strcmp(text, expected_text) == 0);
  allocator_free(text);
  json_destroy(jobject);
  return unit_test_report("refusals", is_equal, name);
}

/**
 * Tests a matrix and a vector under a key of a new JSON object.
 *
 * @return int
 *   The number of failures.
 */
static int check_values_under_a_key(void) {
  double values[] = {1.5, -2.5, 3.5, 4.5};
  struct matrix *matrix_object = matrix_from_array(values, 2, 2);
  struct vector *vector_object = vector_create_with_value(2, 0.5);
  int failures = 0;
  struct json *jobject = matrix_serialize_to_json_object("weights", matrix_object);
  failures += check_json(jobject, "{\"weights\":[[1.5,-2.5],[3.5,4.5]]}", "a matrix under a key");
  jobject = vector_serialize_to_json_object("bias", vector_object);
  failures += check_json(jobject, "{\"bias\":[0.5,0.5]}", "a vector under a key");
  // Without a key there is no object, and the values made for it are freed.
  jobject = matrix_serialize_to_json_object(NULL, matrix_object);
  failures += check_json(jobject, NULL, "a matrix without a key gives NULL");
  jobject = vector_serialize_to_json_object(NULL, vector_object);
  failures += check_json(jobject, NULL, "a vector without a key gives NULL");
  matrix_destroy(matrix_object);
  vector_destroy(vector_object);
  return failures;
}

/**
 * Tests the functions that write JSON, without a matrix or a vector.
 *
 * @return int
 *   The number of failures.
 */
static int check_nothing_to_serialize(void) {
  int failures = 0;
  char *text = matrix_serialize(NULL);
  failures += unit_test_report("refusals", text == NULL, "a missing matrix gives no text");
  allocator_free(text);
  text = vector_serialize(NULL);
  failures += unit_test_report("refusals", text == NULL, "a missing vector gives no text");
  allocator_free(text);
  struct json *jobject = matrix_serialize_to_json(NULL);
  failures += check_json(jobject, NULL, "a missing matrix gives no JSON");
  jobject = vector_serialize_to_json(NULL);
  failures += check_json(jobject, NULL, "a missing vector gives no JSON");
  jobject = matrix_serialize_to_json_object("weights", NULL);
  failures += check_json(jobject, NULL, "a missing matrix under a key gives NULL");
  jobject = vector_serialize_to_json_object("bias", NULL);
  failures += check_json(jobject, NULL, "a missing vector under a key gives NULL");
  return failures;
}

/**
 * Tests the functions that read a text, without a text and with one that isn't
 * JSON.
 *
 * @return int
 *   The number of failures.
 */
static int check_nothing_to_unserialize(void) {
  const char *texts[] = {NULL, "[[1,2"};
  const char *matrix_names[] = {"a missing text gives no matrix", "a broken text gives no matrix"};
  const char *vector_names[] = {"a missing text gives no vector", "a broken text gives no vector"};
  int failures = 0;
  for (int i = 0; i < 2; i++) {
    struct matrix *matrix_object = matrix_unserialize(texts[i]);
    failures += unit_test_report("refusals", matrix_object == NULL, matrix_names[i]);
    matrix_destroy(matrix_object);
    struct vector *vector_object = vector_unserialize(texts[i]);
    failures += unit_test_report("refusals", vector_object == NULL, vector_names[i]);
    vector_destroy(vector_object);
  }
  struct vector *no_vector = vector_unserialize_from_json_object(NULL);
  failures += unit_test_report("refusals", no_vector == NULL, "missing JSON gives no vector");
  vector_destroy(no_vector);
  return failures;
}

/**
 * Tests a key that isn't there, and a destination that the values don't fit
 * into. The destination must stay as it was.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_destinations(void) {
  struct json *parent = json_decode("{\"weights\":[[1,2],[3,4]],\"bias\":[1,2]}");
  const double row_values[] = {DESTINATION_VALUE, DESTINATION_VALUE};
  struct matrix *row = matrix_from_array(row_values, 1, 2);
  struct vector *single = vector_create_with_value(1, DESTINATION_VALUE);
  int failures = 0;
  if (parent == NULL || row == NULL || single == NULL) {
    failures = unit_test_report("refusals", 0, "the JSON object and the destinations are created");
  } else {
    const char *matrix_keys[] = {"absent", "weights"};
    const char *vector_keys[] = {"absent", "bias"};
    const char *names[] = {"an absent key is refused", "a destination that is too small is refused"};
    for (int i = 0; i < 2; i++) {
      int matrix_status = matrix_set_from_json_object(row, matrix_keys[i], parent);
      int vector_status = vector_set_from_json_object(single, vector_keys[i], parent);
      failures += unit_test_report("refusals", matrix_status == 1 && vector_status == 1, names[i]);
    }
    int matrix_is_unchanged = (row->items[0] == DESTINATION_VALUE && row->items[1] == DESTINATION_VALUE);
    failures += unit_test_report("refusals", matrix_is_unchanged, "the matrix is as it was");
    failures += unit_test_report("refusals", single->items[0] == DESTINATION_VALUE, "the vector is as it was");
  }
  json_destroy(parent);
  matrix_destroy(row);
  vector_destroy(single);
  return failures;
}

/**
 * A member that the tests ask for, and whether it can be read.
 */
struct member_row {

  /**
   * The key of the member; NULL when the key is missing.
   *
   * @var const char *key.
   */
  const char *key;

  /**
   * 1 when the JSON object is there, 0 when it is missing.
   *
   * @var int has_object.
   */
  int has_object;

  /**
   * 1 when the member gives its values, 0 when it is refused.
   *
   * @var int is_read.
   */
  int is_read;

  /**
   * What is asked for, for the report.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The members that the tests ask for. The first one is right, and each of the
 * others differs from it in one thing.
 */
static const struct member_row member_rows[] = {
    {"values", 1, 1, "a member that is right"},
    {NULL, 1, 0, "a missing key"},
    {"absent", 1, 0, "a key that is not there"},
    {"number", 1, 0, "a member that is not an array"},
    {"values", 0, 0, "a missing JSON object"},
};

/**
 * Checks what reading one member gave, and prints the result.
 *
 * A member that is right gives its values, and they are written into the
 * destination. A member that is refused gives nothing, and the destination keeps
 * its values.
 *
 * @param const struct member_row *row
 *   The member.
 * @param int has_result
 *   1 when the function that creates an object gave one, otherwise 0.
 * @param int status
 *   What the function that fills a destination returned.
 * @param int is_unchanged
 *   1 when the destination still holds its first values, otherwise 0.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_member(const struct member_row *row, int has_result, int status, int is_unchanged) {
  if (row->is_read == 1) {
    return unit_test_report("refusals", has_result == 1 && status == 0 && is_unchanged == 0, row->name);
  }
  return unit_test_report("refusals", has_result == 0 && status == 1 && is_unchanged == 1, row->name);
}

/**
 * Reads one member of a JSON object as a matrix, into a new one and into one that
 * is there.
 *
 * @param const struct member_row *row
 *   The member.
 * @param struct json *parent
 *   The JSON object with the members.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_matrix_member(const struct member_row *row, struct json *parent) {
  const double first_values[] = {DESTINATION_VALUE, DESTINATION_VALUE};
  struct matrix *destination = matrix_from_array(first_values, 1, 2);
  if (destination == NULL) {
    return unit_test_report("refusals", 0, "the destination is created");
  }
  struct json *given = NULL;
  if (row->has_object == 1) {
    given = parent;
  }
  struct matrix *result = matrix_get_and_unserialize_from_json_object(row->key, given);
  const int status = matrix_set_from_json_object(destination, row->key, given);
  const int is_unchanged = (destination->items[0] == DESTINATION_VALUE && destination->items[1] == DESTINATION_VALUE);
  const int failures = check_member(row, result != NULL, status, is_unchanged);
  matrix_destroy(result);
  matrix_destroy(destination);
  return failures;
}

/**
 * Reads one member of a JSON object as a vector, into a new one and into one that
 * is there.
 *
 * @param const struct member_row *row
 *   The member.
 * @param struct json *parent
 *   The JSON object with the members.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int check_vector_member(const struct member_row *row, struct json *parent) {
  struct vector *destination = vector_create_with_value(2, DESTINATION_VALUE);
  if (destination == NULL) {
    return unit_test_report("refusals", 0, "the destination is created");
  }
  struct json *given = NULL;
  if (row->has_object == 1) {
    given = parent;
  }
  struct vector *result = vector_get_and_unserialize_from_json_object(row->key, given);
  const int status = vector_set_from_json_object(destination, row->key, given);
  const int is_unchanged = (destination->items[0] == DESTINATION_VALUE && destination->items[1] == DESTINATION_VALUE);
  const int failures = check_member(row, result != NULL, status, is_unchanged);
  vector_destroy(result);
  vector_destroy(destination);
  return failures;
}

/**
 * Checks each member of the table, as a matrix and as a vector, and a destination
 * that is missing.
 *
 * @return int
 *   The number of failures.
 */
static int check_members(void) {
  struct json *matrix_parent = json_decode("{\"values\":[[1,2]],\"number\":1}");
  struct json *vector_parent = json_decode("{\"values\":[1,2],\"number\":1}");
  int failures = 0;
  if (matrix_parent == NULL || vector_parent == NULL) {
    failures = unit_test_report("refusals", 0, "the JSON objects are created");
  } else {
    const int row_count = sizeof member_rows / sizeof member_rows[0];
    printf("Members read as a matrix:\n");
    for (int i = 0; i < row_count; i++) {
      failures += check_matrix_member(&member_rows[i], matrix_parent);
    }
    int status = matrix_set_from_json_object(NULL, "values", matrix_parent);
    failures += unit_test_report("refusals", status == 1, "a missing destination");
    printf("Members read as a vector:\n");
    for (int i = 0; i < row_count; i++) {
      failures += check_vector_member(&member_rows[i], vector_parent);
    }
    status = vector_set_from_json_object(NULL, "values", vector_parent);
    failures += unit_test_report("refusals", status == 1, "a missing destination");
  }
  json_destroy(matrix_parent);
  json_destroy(vector_parent);
  return failures;
}

/**
 * Tests the two internal functions that both serializers read with.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_json_arguments(void) {
  struct json *number = json_number(1.5);
  double value = DESTINATION_VALUE;
  int failures = 0;
  int status = matrix_internal_number_from_json(NULL, &value);
  failures += unit_test_report("refusals", status == 1 && value == DESTINATION_VALUE, "a missing member is refused");
  status = matrix_internal_number_from_json(number, NULL);
  failures += unit_test_report("refusals", status == 1, "a missing place for the number is refused");
  status = matrix_internal_count_members(number, NULL);
  failures += unit_test_report("refusals", status == 1, "a missing place for the count is refused");
  json_destroy(number);
  return failures;
}

/**
 * How many copies each reader takes. The text as it is comes last and counts too. When a
 * number changes, a reader is stricter or less strict than before: look whether that is
 * right.
 */
#define TAKEN_MATRICES 50
#define TAKEN_VECTORS 38

/**
 * Copies a damaged copy into a block with a zero byte at its end.
 *
 * @param const char *text
 *   The damaged copy, in a block of exactly length bytes, with no zero byte
 *   behind it.
 * @param size_t length
 *   How many bytes the copy has.
 *
 * @return char*
 *   The copy, with a zero byte at its end; otherwise NULL.
 */
static char *copy_with_end(const char *text, size_t length) {
  // Room for the bytes and for the zero byte at the end.
  char *copy = allocator_allocate(length + 1, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  // Every byte of the block is set below, so no uninitialized byte can be read.
  if (length > 0 && text != NULL) {
    memcpy(copy, text, length);
  }
  // End the text.
  copy[length] = '\0';
  return copy;
}

/**
 * Tells whether every value of a matrix is a finite number.
 *
 * @param struct matrix *object
 *   The matrix to check.
 *
 * @return int
 *   1 when every value is finite, otherwise 0.
 */
static int matrix_values_are_finite(struct matrix *object) {
  int value_count = object->rows * object->columns;
  for (int i = 0; i < value_count; i++) {
    if (isfinite(object->items[i]) == 0) {
      return 0;
    }
  }
  return 1;
}

/**
 * Tells whether every value of a vector is a finite number.
 *
 * @param struct vector *object
 *   The vector to check.
 *
 * @return int
 *   1 when every value is finite, otherwise 0.
 */
static int vector_values_are_finite(struct vector *object) {
  for (int i = 0; i < object->capacity; i++) {
    if (isfinite(object->items[i]) == 0) {
      return 0;
    }
  }
  return 1;
}

/**
 * Tells whether a matrix writes the same text after it is read back.
 *
 * @param struct matrix *object
 *   The matrix to write, read and write again.
 *
 * @return int
 *   1 when both texts are the same, otherwise 0.
 */
static int matrix_round_trip_keeps_text(struct matrix *object) {
  // Write the object, then read the text back.
  char *first_text = matrix_serialize(object);
  if (first_text == NULL) {
    return 0;
  }
  struct matrix *again = matrix_unserialize(first_text);
  if (again == NULL) {
    allocator_free(first_text);
    return 0;
  }
  // Write the object read back, and compare the two texts.
  char *second_text = matrix_serialize(again);
  matrix_destroy(again);
  if (second_text == NULL) {
    allocator_free(first_text);
    return 0;
  }
  int is_same = (strcmp(first_text, second_text) == 0);
  allocator_free(first_text);
  allocator_free(second_text);
  return is_same;
}

/**
 * Tells whether a vector writes the same text after it is read back.
 *
 * @param struct vector *object
 *   The vector to write, read and write again.
 *
 * @return int
 *   1 when both texts are the same, otherwise 0.
 */
static int vector_round_trip_keeps_text(struct vector *object) {
  // Write the object, then read the text back.
  char *first_text = vector_serialize(object);
  if (first_text == NULL) {
    return 0;
  }
  struct vector *again = vector_unserialize(first_text);
  if (again == NULL) {
    allocator_free(first_text);
    return 0;
  }
  // Write the object read back, and compare the two texts.
  char *second_text = vector_serialize(again);
  vector_destroy(again);
  if (second_text == NULL) {
    allocator_free(first_text);
    return 0;
  }
  int is_same = (strcmp(first_text, second_text) == 0);
  allocator_free(first_text);
  allocator_free(second_text);
  return is_same;
}

/**
 * Takes one damaged copy of a matrix text, and checks what the reader does.
 *
 * A copy that the reader refuses is right. A copy it takes holds only finite
 * numbers, and writes the same text when it is written, read and written
 * again.
 *
 * @param const char *text
 *   The damaged copy, in a block of exactly length bytes, with no zero byte
 *   behind it.
 * @param size_t length
 *   How many bytes the copy has.
 * @param void *context
 *   How many copies were taken so far: a size_t.
 *
 * @return int
 *   0 when the copy is taken or refused as it should be, otherwise 1.
 */
static int damaged_matrix_reader(const char *text, size_t length, void *context) {
  size_t *taken_count = context;
  // The functions take a C text, so the copy gets a zero byte of its own.
  char *copy = copy_with_end(text, length);
  if (copy == NULL) {
    return 1;
  }
  struct matrix *object = matrix_unserialize(copy);
  allocator_free(copy);
  if (object == NULL) {
    return 0;
  }
  if (matrix_values_are_finite(object) == 0) {
    matrix_destroy(object);
    return 1;
  }
  if (matrix_round_trip_keeps_text(object) == 0) {
    matrix_destroy(object);
    return 1;
  }
  matrix_destroy(object);
  (*taken_count)++;
  return 0;
}

/**
 * Takes one damaged copy of a vector text, and checks what the reader does.
 *
 * A copy that the reader refuses is right. A copy it takes holds only finite
 * numbers, and writes the same text when it is written, read and written
 * again.
 *
 * @param const char *text
 *   The damaged copy, in a block of exactly length bytes, with no zero byte
 *   behind it.
 * @param size_t length
 *   How many bytes the copy has.
 * @param void *context
 *   How many copies were taken so far: a size_t.
 *
 * @return int
 *   0 when the copy is taken or refused as it should be, otherwise 1.
 */
static int damaged_vector_reader(const char *text, size_t length, void *context) {
  size_t *taken_count = context;
  // The functions take a C text, so the copy gets a zero byte of its own.
  char *copy = copy_with_end(text, length);
  if (copy == NULL) {
    return 1;
  }
  struct vector *object = vector_unserialize(copy);
  allocator_free(copy);
  if (object == NULL) {
    return 0;
  }
  if (vector_values_are_finite(object) == 0) {
    vector_destroy(object);
    return 1;
  }
  if (vector_round_trip_keeps_text(object) == 0) {
    vector_destroy(object);
    return 1;
  }
  vector_destroy(object);
  (*taken_count)++;
  return 0;
}

/**
 * Gives the matrix reader every damaged copy of a matrix with two rows of
 * three numbers: a negative number, a fraction and a number with an
 * exponent.
 *
 * @return int
 *   The number of failed cases.
 */
static int check_damaged_matrix(void) {
  const char *text = "[[-1.5,0.25,2.5],[-3.5,4.5,1e308]]";
  size_t length = strlen(text);
  size_t taken_count = 0;
  int failures = unit_test_damaged_texts("every damaged copy of a matrix", text, length, damaged_matrix_reader, &taken_count);
  if (taken_count != TAKEN_MATRICES) {
    printf("%zu copies of a matrix were taken, and not %d.\n", taken_count, TAKEN_MATRICES);
  }
  return failures + unit_test_report("matrix_unserialize()", taken_count == TAKEN_MATRICES, "it takes as many damaged copies as it should");
}

/**
 * Gives the vector reader every damaged copy of a vector of four numbers
 * written as strings, as version 1 wrote them: a negative number, a
 * fraction and a number with an exponent.
 *
 * @return int
 *   The number of failed cases.
 */
static int check_damaged_vector(void) {
  const char *text = "[\"1.5\",\"-2.5\",\"0.25\",\"1e308\"]";
  size_t length = strlen(text);
  size_t taken_count = 0;
  int failures = unit_test_damaged_texts("every damaged copy of a vector", text, length, damaged_vector_reader, &taken_count);
  if (taken_count != TAKEN_VECTORS) {
    printf("%zu copies of a vector were taken, and not %d.\n", taken_count, TAKEN_VECTORS);
  }
  return failures + unit_test_report("vector_unserialize()", taken_count == TAKEN_VECTORS, "it takes as many damaged copies as it should");
}

/** {@inheritdoc} */
int refusal_tests(void) {
  printf("------------ Refused Arguments Tests. ------------\n");
  int failures = 0;
  failures += check_values_under_a_key();
  failures += check_nothing_to_serialize();
  failures += check_nothing_to_unserialize();
  failures += check_refused_destinations();
  failures += check_members();
  failures += check_missing_json_arguments();
  failures += check_damaged_matrix();
  failures += check_damaged_vector();
  if (failures > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

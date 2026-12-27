/**
 * @file json_numbers.c
 * @brief A list of numbers as a JSON array: how it is written, read and counted.
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <strutils.h>
#include "json_numbers.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(INT_MAX == 2147483647, "libmatrixmath_serializer needs an int of 32 bits: it counts the rows, the columns and the members of an array");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libmatrixmath_serializer needs the usual double of 64 bits (IEEE 754): a number must read back the same on every machine");

/**
 * Add a number to the end of an array.
 *
 * @param struct json *numbers
 *   The array.
 * @param double value
 *   The number.
 *
 * @return int
 *   0 on success. 1 for a NaN or an infinity, or without memory.
 */
static int add_number(struct json *numbers, double value) {
  // JSON has no form for them (RFC 8259, section 6).
  if (isfinite(value) == 0) {
    return 1;
  }
  struct json *number = json_number(value);
  if (number == NULL) {
    return 1;
  }
  // An array takes every value without a key, so the call can't fail.
  (void)json_push(numbers, number);
  return 0;
}

/** {@inheritdoc} */
struct json *matrix_internal_numbers_to_json(const double *values, int count) {
  struct json *numbers = json_array();
  if (numbers == NULL) {
    return NULL;
  }
  for (int i = 0; i < count; i++) {
    if (add_number(numbers, values[i]) != 0) {
      json_destroy(numbers);
      return NULL;
    }
  }
  return numbers;
}

/**
 * Turn a JSON number into a double.
 *
 * A decoded text has no NaN and no infinity, but a tree that a program built can have one.
 *
 * @param struct json *member
 *   The node, of type JSON_NUMBER.
 * @param double *value
 *   The place for the number. It changes on success only.
 *
 * @return int
 *   0 on success. 1 when the node has no value, or one that isn't finite.
 */
static int read_number_node(struct json *member, double *value) {
  if (member->value == NULL) {
    return 1;
  }
  double stored_value = json_value_to_double(member->value);
  if (isfinite(stored_value) == 0) {
    return 1;
  }
  *value = stored_value;
  return 0;
}

/** {@inheritdoc} */
int matrix_internal_number_from_json(struct json *member, double *value) {
  if (member == NULL || value == NULL) {
    return 1;
  }
  if (member->type == JSON_NUMBER) {
    return read_number_node(member, value);
  }
  if (member->type == JSON_STRING) {
    return st_parse_double(member->value, value);
  }
  return 1;
}

/** {@inheritdoc} */
int matrix_internal_numbers_from_json(struct json *first, double *values) {
  int index = 0;
  for (struct json *member = first; member != NULL; member = member->next) {
    if (matrix_internal_number_from_json(member, &values[index]) != 0) {
      return 1;
    }
    index++;
  }
  return 0;
}

/** {@inheritdoc} */
int matrix_internal_count_members(struct json *first, int *count) {
  if (count == NULL) {
    return 1;
  }
  int members_seen = 0;
  for (struct json *member = first; member != NULL; member = member->next) {
    if (members_seen == INT_MAX) {
      return 1;
    }
    members_seen++;
  }
  *count = members_seen;
  return 0;
}

/** {@inheritdoc} */
int matrix_internal_count_array(struct json *array, int *count) {
  if (array == NULL || array->type != JSON_ARRAY || array->value == NULL) {
    return 1;
  }
  return matrix_internal_count_members(array->value, count);
}

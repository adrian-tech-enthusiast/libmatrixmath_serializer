/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file json_numbers.c
 * @brief Read a JSON array of numbers. Which number is refused stands here only.
 */

#include <float.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <json_status_codes.h>
#include <json_tree.h>
#include <num.h>
#include <str_number.h>
#include <str_status_codes.h>
#include "json_numbers.h"
#include "refusal.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise stops here with the
 * message.
 */
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libmatrixmath_serializer needs the usual double of 64 bits (IEEE 754): a number must read back the same on every machine");

/**
 * The room for the sentence about one element.
 */
#define TEXT_SIZE 64

/** {@inheritdoc} */
size_t serializer_internal_count_elements(const struct json *array, size_t row, struct json_error *reason) {
  if (array == NULL) {
    serializer_internal_refuse(reason, JSON_BAD_ARGUMENT, row, "there is no array");
    return 0;
  }

  // An object has children too, but they are no elements.
  enum json_type type = json_type(array);
  if (type != JSON_ARRAY && type != JSON_NUMBERS) {
    serializer_internal_refuse(reason, JSON_WRONG_TYPE, row, "this is no array");
    return 0;
  }
  size_t count = json_count(array);
  if (count == 0) {
    serializer_internal_refuse(reason, JSON_TOO_SMALL, row, "there are no elements");
  }
  return count;
}

/**
 * Refuse an element.
 *
 * @param struct json_error *reason
 *   Receives the reason.
 * @param enum json_status status
 *   What reading the element gave. JSON_NO_MEMORY says nothing about the element.
 * @param size_t row
 *   Its row, from 1, or 0.
 * @param size_t index
 *   Its place in the array, from 0. The reason counts from 1.
 */
static void refuse_element(struct json_error *reason, enum json_status status, size_t row, size_t index) {
  if (status == JSON_NO_MEMORY) {
    serializer_internal_refuse_without_memory(reason);
    return;
  }
  char text[TEXT_SIZE];
  (void)snprintf(text, sizeof(text), "element %zu is no finite number", index + 1); // It always fits.
  serializer_internal_refuse(reason, status, row, text);
}

/**
 * Read a number that version 1 wrote as a string.
 *
 * @param const char *text
 *   The string.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return enum json_status
 *   JSON_OK, JSON_NO_MEMORY, or JSON_WRONG_TYPE for a text that is no finite number.
 */
static enum json_status read_text(const char *text, double *value_out) {
  enum str_status status = str_parse_double(text, value_out);
  if (status == STR_OK) {
    return JSON_OK;
  }
  return (status == STR_NO_MEMORY) ? JSON_NO_MEMORY : JSON_WRONG_TYPE;
}

/**
 * Read one element.
 *
 * @param const struct json *node
 *   The element.
 * @param double *value_out
 *   Receives the number.
 *
 * @return enum json_status
 *   JSON_OK for a finite number, and for a string that is one. Otherwise what is wrong with it.
 */
static enum json_status read_element(const struct json *node, double *value_out) {
  const char *text = json_node_to_text(node);
  if (text != NULL) {
    return read_text(text, value_out);
  }
  enum json_status status = json_node_to_double(node, value_out);
  return (status == JSON_OK && !num_is_finite(*value_out)) ? JSON_NOT_FINITE : status;
}

/**
 * Read the numbers of an array that has a node for each of them.
 *
 * @param const struct json *array
 *   The array.
 * @param size_t row
 *   The row that it is, from 1, or 0.
 * @param double *values_out
 *   The place for the numbers.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return bool
 *   True when all are read.
 */
static bool read_nodes(const struct json *array, size_t row, double *values_out, struct json_error *reason) {
  size_t index = 0;
  for (const struct json *node = json_first_child(array); node != NULL; node = json_next(node)) {
    enum json_status status = read_element(node, &values_out[index]);
    if (status != JSON_OK) {
      refuse_element(reason, status, row, index);
      return false;
    }
    index++;
  }
  return true;
}

/** {@inheritdoc} */
bool serializer_internal_read_numbers(const struct json *array, size_t row, double *values_out, struct json_error *reason) {
  const double *numbers = json_node_to_numbers(array);
  if (numbers == NULL) {
    return read_nodes(array, row, values_out, reason);
  }
  size_t count = json_count(array);
  for (size_t i = 0; i < count; i++) {
    if (!num_is_finite(numbers[i])) {
      refuse_element(reason, JSON_NOT_FINITE, row, i);
      return false;
    }
    values_out[i] = numbers[i];
  }
  return true;
}

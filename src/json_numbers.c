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
 * @brief A list of numbers as a JSON array: how it is written, read and counted.
 */

#include <float.h>
#include <stddef.h>
#include <json.h>
#include <num.h>
#include <strutils.h>
#include "json_numbers.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libmatrixmath_serializer needs the usual double of 64 bits (IEEE 754): a number must read back the same on every machine");

/** {@inheritdoc} */
struct json* serializer_internal_numbers_to_json(const double *values, int count) {
  struct json *array = json_array();
  int status = 0;
  for (int i = 0; i < count && status == 0; i++) {
    // There is no node for a NaN or an infinity, and a missing node is refused.
    struct json *number = json_number(values[i]);
    status = json_array_add(array, number);
  }
  if (status != 0) {
    json_destroy(array);
    return NULL;
  }
  return array;
}

/**
 * Read one number.
 *
 * @param const struct json *node
 *   The number, or a string that is one, as version 1 wrote it.
 * @param double *value
 *   The place for the number. It changes on success only.
 *
 * @return int
 *   0 on success. 1 when the node is something else, or a string that isn't one finite number.
 */
static int read_number(const struct json *node, double *value) {
  const char *text = json_node_to_text(node);
  if (text == NULL) {
    return json_node_to_double(node, value);
  }
  enum st_number_status status = st_parse_double(text, value);
  return status != ST_NUMBER_READ;
}

/** {@inheritdoc} */
int serializer_internal_numbers_from_json(const struct json *array, double *values) {
  int index = 0;
  for (const struct json *node = json_first_child(array); node != NULL; node = json_next(node)) {
    if (read_number(node, &values[index]) != 0) {
      return 1;
    }
    index++;
  }
  return 0;
}

/** {@inheritdoc} */
int serializer_internal_count_to_int(size_t count) {
  return num_fits_int(count) ? (int)count : 0;
}

/** {@inheritdoc} */
int serializer_internal_count_elements(const struct json *array) {
  // An object has children too, but they are no elements.
  if (json_type(array) != JSON_ARRAY) {
    return 0;
  }
  size_t count = json_count(array);
  return serializer_internal_count_to_int(count);
}

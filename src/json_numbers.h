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
 * @file json_numbers.h
 * @brief A list of numbers as a JSON array. A vector is one such list, and each row of a matrix is
 *   one.
 */

#ifndef JSON_NUMBERS_H
#define JSON_NUMBERS_H

#include <stddef.h>
#include <json.h>

/**
 * Create a JSON array of numbers.
 *
 * @param const double *values
 *   The numbers.
 * @param int count
 *   How many there are.
 *
 * @return struct json*
 *   The array. NULL when a number is a NaN or an infinity, or without memory.
 */
struct json* serializer_internal_numbers_to_json(const double *values, int count);

/**
 * Read the numbers of a JSON array.
 *
 * @param const struct json *array
 *   The array.
 * @param double *values
 *   The place for the numbers, with room for each element.
 *
 * @return int
 *   0 on success, and 1 at the first element that is no number. The places before it are written
 *   then.
 */
int serializer_internal_numbers_from_json(const struct json *array, double *values);

/**
 * Turn a number of elements into an int, in which a vector and a matrix count.
 *
 * It is a function of its own so that a test can give it a count above INT_MAX: an array with so
 * many elements needs more than 100 GB.
 *
 * @param size_t count
 *   The number of elements.
 *
 * @return int
 *   The same number, or 0 when it is larger than INT_MAX. No vector and no matrix has 0 values, so
 *   0 is refused by the functions that create them.
 */
int serializer_internal_count_to_int(size_t count);

/**
 * Count the elements of a JSON array.
 *
 * @param const struct json *array
 *   The node, or NULL.
 *
 * @return int
 *   Their number. 0 when there is none, when there are more than INT_MAX, or when the node is
 *   missing or no array.
 */
int serializer_internal_count_elements(const struct json *array);

#endif // JSON_NUMBERS_H

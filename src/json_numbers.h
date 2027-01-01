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
 * @brief Read a JSON array of numbers. A vector is one such array, and each row of a matrix is one.
 *
 * There are two kinds of them. json_decode() gives a node for each number. json_numbers() gives one
 * node for all, and a tree has it that was never written as a text.
 */

#ifndef JSON_NUMBERS_H
#define JSON_NUMBERS_H

#include <stdbool.h>
#include <stddef.h>
#include <json_status_codes.h>
#include <json_tree.h>

/**
 * Count the elements of an array.
 *
 * @param const struct json *array
 *   The node, or NULL.
 * @param size_t row
 *   The row that it is, from 1, for the reason. 0 when it is no row.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return size_t
 *   Their number. 0 when the node is refused: it is missing, it is no array, or it is empty.
 */
size_t serializer_internal_count_elements(const struct json *array, size_t row, struct json_error *reason);

/**
 * Read all numbers of an array.
 *
 * @param const struct json *array
 *   The array, which serializer_internal_count_elements() has counted.
 * @param size_t row
 *   The row that it is, as there.
 * @param double *values_out
 *   The place for the numbers, with room for each element.
 * @param struct json_error *reason
 *   Receives the reason of a refusal.
 *
 * @return bool
 *   True when all are read. False at the first element that is no finite number. The places before
 *   it are written then.
 */
bool serializer_internal_read_numbers(const struct json *array, size_t row, double *values_out, struct json_error *reason);

#endif // JSON_NUMBERS_H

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
 * @file refusal.h
 * @brief Say why an array is refused, in the struct that libjson has for it.
 *
 * The functions of src/ have a struct of their own for the reason, which is always there. Only the
 * public ones know that the program may have given none.
 */

#ifndef REFUSAL_H
#define REFUSAL_H

#include <stddef.h>
#include <json_status_codes.h>

/**
 * Write a reason.
 *
 * @param struct json_error *reason
 *   The place for it.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param size_t row
 *   The row of a matrix that it is about, from 1. It stands in front of the text then. 0 for a
 *   vector, and for the matrix as a whole.
 * @param const char *text
 *   The reason, with at most 120 characters.
 */
void serializer_internal_refuse(struct json_error *reason, enum json_status status, size_t row, const char *text);

/**
 * Write that an array has the wrong length.
 *
 * @param struct json_error *reason
 *   The place for the reason.
 * @param size_t row
 *   The row that it is about, as for serializer_internal_refuse().
 * @param size_t count
 *   How many elements or rows there are.
 * @param size_t needed_count
 *   How many have to be there: another number.
 * @param const char *items
 *   What is counted: "elements" or "rows".
 */
void serializer_internal_refuse_count(struct json_error *reason, size_t row, size_t count, size_t needed_count, const char *items);

/**
 * Write that there is not enough memory, with the words of libjson. So a program reads the same
 * whether json_decode() or a function of this library ran out of it.
 *
 * @param struct json_error *reason
 *   The place for the reason.
 */
void serializer_internal_refuse_without_memory(struct json_error *reason);

/**
 * Hand a reason to the program.
 *
 * @param const struct json_error *reason
 *   The reason, also the one that says JSON_OK.
 * @param struct json_error *error_out
 *   The place of the program, or NULL.
 */
void serializer_internal_give_reason(const struct json_error *reason, struct json_error *error_out);

#endif // REFUSAL_H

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
 * @file json_texts.h
 * @brief Write a vector or a matrix as a whole JSON text, and read it back, for the tests.
 */

#ifndef JSON_TEXTS_H
#define JSON_TEXTS_H

#include <json_status_codes.h>
#include <matrixmath.h>

/**
 * Write a vector as a JSON text.
 *
 * @param const struct vector *vector
 *   The vector, or NULL.
 * @param struct json_error *error
 *   Receives the reason of a refusal, or NULL.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the vector is refused, or
 *   without memory.
 */
char* write_vector_text(const struct vector *vector, struct json_error *error);

/**
 * Read a vector from a JSON text that has nothing else.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param struct json_error *error
 *   Receives the reason of a refusal: that of json_decode(), or that of vector_from_json().
 *
 * @return struct vector*
 *   The vector, which the caller destroys. NULL when the text is refused, or without memory.
 */
struct vector* read_vector_text(const char *text, struct json_error *error);

/**
 * Write a matrix as a JSON text.
 *
 * @param const struct matrix *matrix
 *   The matrix, or NULL.
 * @param struct json_error *error
 *   Receives the reason of a refusal, or NULL.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the matrix is refused, or
 *   without memory.
 */
char* write_matrix_text(const struct matrix *matrix, struct json_error *error);

/**
 * Read a matrix from a JSON text that has nothing else.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param struct json_error *error
 *   Receives the reason of a refusal: that of json_decode(), or that of matrix_from_json().
 *
 * @return struct matrix*
 *   The matrix, which the caller destroys. NULL when the text is refused, or without memory.
 */
struct matrix* read_matrix_text(const char *text, struct json_error *error);

#endif // JSON_TEXTS_H

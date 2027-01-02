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
 * @file matrixmath_serializer.h
 * @brief Give vectors and matrices to a JSON tree of libjson, and read them back with the same
 *   bits.
 *
 * A vector is an array of its numbers, such as [1.5,2]. A matrix is an array of its rows, such as
 * [[1.5,2],[3,4]]. json_encode() and json_save() write the tree, and json_decode() and json_open()
 * read it.
 *
 * - Two ways to read: a function with _from_ in its name makes a new object, and the program
 *   destroys it. One with _read_ fills an object of the program, and refuses an array with another
 *   size.
 * - Why something was refused: each function that reads takes a struct json_error, as those of
 *   libjson do. The reason names the place in the array, counted from 1, such as "row 2: element 3
 *   is no finite number". It may be NULL for a program that doesn't need it. Its line and its
 *   column are always 0, because a tree doesn't know where its nodes stood in the text.
 * - Numbers: every finite double comes back with the same bits, also -0. JSON has no NaN and no
 *   infinity (RFC 8259, section 6). A tree takes them, and json_encode() refuses it then with
 *   JSON_NOT_FINITE. The functions that read refuse them too.
 * - Texts as numbers: version 1 of the library wrote each number as a string, such as "1.5". A
 *   string that is one finite number still counts as this number.
 * - Memory: all of it comes from liballocator. A tree goes back with json_destroy(), a vector with
 *   vector_destroy() and a matrix with matrix_destroy().
 * - Threads: the library keeps nothing between two calls, so several threads can use it at the same
 *   time, each with a tree and with objects of its own.
 *
 * @see https://www.rfc-editor.org/rfc/rfc8259
 *   RFC 8259, "The JavaScript Object Notation (JSON) Data Interchange Format", 2017.
 */

#ifndef MATRIXMATH_SERIALIZER_H
#define MATRIXMATH_SERIALIZER_H

#include <json_status_codes.h>
#include <json_tree.h>
#include <matrixmath.h>

/**
 * Create the JSON array of a vector, which is one node of JSON_NUMBERS.
 *
 * It can stand in the call that adds it. An object or an array remembers that a child was missing,
 * and json_encode() refuses the whole tree then, so nobody has to ask here:
 *
 *   json_object_add(model, "bias", vector_to_json(bias));
 *
 * @param const struct vector *vector
 *   The vector, whose values the array copies.
 *
 * @return struct json*
 *   The array. NULL when the vector has no values, as vector_has_values() says it, or the memory is
 *   missing. A tree calls both of them missing memory, because it can't tell them apart.
 */
struct json* vector_to_json(const struct vector *vector);

/**
 * Create the JSON array of a matrix: an array with one node of JSON_NUMBERS for each row.
 *
 * It is added to a tree as the array of vector_to_json() is.
 *
 * @param const struct matrix *matrix
 *   The matrix, whose values the array copies.
 *
 * @return struct json*
 *   The array. NULL when the matrix has no values, as matrix_has_values() says it, or the memory is
 *   missing.
 */
struct json* matrix_to_json(const struct matrix *matrix);

/**
 * Create a vector from a JSON array of numbers.
 *
 * @param const struct json *array
 *   The array, which stays as it is. It can be the answer of json_find(): a member that isn't there
 *   is refused.
 * @param struct json_error *error
 *   Receives the reason, or NULL.
 *
 * @return struct vector*
 *   The vector, or NULL. The status in the error is JSON_OK, or the first one that fits:
 *   - JSON_BAD_ARGUMENT when there is no array.
 *   - JSON_WRONG_TYPE when the node is something else, or an element is no number.
 *   - JSON_TOO_SMALL when the array is empty.
 *   - JSON_NOT_FINITE for an element that is NaN or infinite. Only a tree that a program built can
 *     have one.
 *   - JSON_NO_MEMORY.
 */
struct vector* vector_from_json(const struct json *array, struct json_error *error);

/**
 * Create a matrix from a JSON array of its rows.
 *
 * @param const struct json *array
 *   The array, which stays as it is, as for vector_from_json().
 * @param struct json_error *error
 *   Receives the reason, or NULL.
 *
 * @return struct matrix*
 *   The matrix, or NULL. The status in the error is as for vector_from_json(), and also:
 *   - JSON_WRONG_TYPE when a row is no array.
 *   - JSON_TOO_SMALL when a row is empty or shorter than the first one.
 *   - JSON_TOO_LARGE when a row is longer than the first one.
 */
struct matrix* matrix_from_json(const struct json *array, struct json_error *error);

/**
 * Fill a vector of the program from a JSON array with as many numbers.
 *
 * @param const struct json *array
 *   The array, which stays as it is, as for vector_from_json().
 * @param struct vector *vector_out
 *   The vector. When the answer isn't JSON_OK, its values are as before.
 * @param struct json_error *error
 *   Receives the reason, or NULL.
 *
 * @return enum json_status
 *   The status that stands in the error too. It is JSON_OK, or as for vector_from_json(), and also:
 *   - JSON_BAD_ARGUMENT when the vector has no values.
 *   - JSON_TOO_SMALL when the array has fewer numbers than the vector, and JSON_TOO_LARGE when it
 *     has more.
 */
enum json_status vector_read_json(const struct json *array, struct vector *vector_out, struct json_error *error);

/**
 * Fill a matrix of the program from a JSON array of as many rows with as many numbers.
 *
 * @param const struct json *array
 *   The array, which stays as it is, as for vector_from_json().
 * @param struct matrix *matrix_out
 *   The matrix. When the answer isn't JSON_OK, its values are as before.
 * @param struct json_error *error
 *   Receives the reason, or NULL.
 *
 * @return enum json_status
 *   The status that stands in the error too. It is JSON_OK, or as for vector_from_json(), and also:
 *   - JSON_BAD_ARGUMENT when the matrix has no values.
 *   - JSON_WRONG_TYPE when a row is no array.
 *   - JSON_TOO_SMALL when there are fewer rows than in the matrix, or a row has fewer numbers, and
 *     JSON_TOO_LARGE when there are more.
 */
enum json_status matrix_read_json(const struct json *array, struct matrix *matrix_out, struct json_error *error);

#endif // MATRIXMATH_SERIALIZER_H

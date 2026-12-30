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
 * @brief Write vectors and matrices as JSON, and read them back with the same bits.
 *
 * A vector is an array of its numbers, such as [1.5,2]. A matrix is an array of its rows, such as
 * [[1.5,2],[3,4]]. Each of them can be a whole text, or a node of a larger JSON tree of libjson.
 *
 * - **Memory:** all of it comes from liballocator. A text goes back with allocator_free(), a node
 *   with json_destroy(), a vector with vector_destroy() and a matrix with matrix_destroy(); never
 *   with free().
 * - **What is refused:** the readers refuse what isn't a vector or a matrix, and the functions that
 *   write refuse what no reader would take: NULL, an object without values, one that was only set
 *   to 0, and a NaN or an infinity, which JSON doesn't have (RFC 8259, section 6). The answer is
 *   NULL then, as it is without memory. The library prints nothing.
 * - **errno:** it isn't a part of the answer. After a NULL it can say EINVAL where memory was
 *   missing, or nothing at all.
 * - **Numbers:** every finite double comes back with the same bits, also -0. In a text from
 *   elsewhere, a number that is too large for a double is refused. One that is too small becomes
 *   the nearest double, or 0, and one with more digits than a double has becomes the nearest one: a
 *   whole number above 2^53 (9007199254740992) can become its neighbor.
 *
 * @see https://www.rfc-editor.org/rfc/rfc8259
 *   RFC 8259, "The JavaScript Object Notation (JSON) Data Interchange Format", 2017.
 */

#ifndef MATRIXMATH_SERIALIZER_H
#define MATRIXMATH_SERIALIZER_H

#include <json.h>
#include <matrixmath.h>

/**
 * Create the JSON array of a vector.
 *
 * As a member of an object, it gets its key there. One look at the status is enough, because
 * json_object_add() refuses a missing node, and frees one that it can't add:
 *
 *   struct json *weights = vector_to_json(vector);
 *   int status = json_object_add(model, "weights", weights);
 *
 * @param const struct vector *vector
 *   The vector.
 *
 * @return struct json*
 *   The array, or NULL. It is the caller's, until an object or another array takes it.
 */
struct json* vector_to_json(const struct vector *vector);

/**
 * Create a vector from a JSON array of numbers.
 *
 * A string that is one finite number, such as "1.5", counts as this number: version 1 of the
 * library wrote its files so. st_parse_double() of libstr reads it, which takes some forms that a
 * number of JSON doesn't have: "+1.5", ".5", "1." and "01".
 *
 * The array can be a member of an object. When there is no such member, there is no vector:
 *
 *   const struct json *weights = json_find_node(model, "weights", '\0');
 *   struct vector *vector = vector_from_json(weights);
 *
 * @param const struct json *array
 *   The array. It stays as it is, and stays the caller's.
 *
 * @return struct vector*
 *   The vector. NULL when the node is NULL or no array, when the array is empty or has more than
 *   INT_MAX elements, when an element is no number, or without memory.
 */
struct vector* vector_from_json(const struct json *array);

/**
 * Write a vector as a JSON text.
 *
 * @param const struct vector *vector
 *   The vector.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(), or NULL.
 */
char* vector_serialize(const struct vector *vector);

/**
 * Create a vector from a JSON text.
 *
 * To learn where a text is wrong, read it with json_decode_with_error(), and give the tree to
 * vector_from_json().
 *
 * @param const char *text
 *   The text, which has this array and nothing else.
 *
 * @return struct vector*
 *   The vector. NULL when the text is NULL or no JSON, or vector_from_json() refuses what it says.
 */
struct vector* vector_unserialize(const char *text);

/**
 * Create the JSON array of a matrix: an array of its rows, each of them an array of numbers.
 *
 * It becomes a member of an object as the array of vector_to_json() does.
 *
 * @param const struct matrix *matrix
 *   The matrix.
 *
 * @return struct json*
 *   The array, or NULL. It is the caller's, until an object or another array takes it.
 */
struct json* matrix_to_json(const struct matrix *matrix);

/**
 * Create a matrix from a JSON array of its rows.
 *
 * Its numbers may be strings, as in vector_from_json().
 *
 * @param const struct json *array
 *   The array. It stays as it is, and stays the caller's.
 *
 * @return struct matrix*
 *   The matrix. NULL when the node is NULL or no array, when a row is no array, is empty or has
 *   another length than the first one, when there is no row, when there are more than INT_MAX
 *   numbers, when one of them is no number, or without memory.
 */
struct matrix* matrix_from_json(const struct json *array);

/**
 * Write a matrix as a JSON text.
 *
 * @param const struct matrix *matrix
 *   The matrix.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(), or NULL.
 */
char* matrix_serialize(const struct matrix *matrix);

/**
 * Create a matrix from a JSON text.
 *
 * @param const char *text
 *   The text, which has this array and nothing else.
 *
 * @return struct matrix*
 *   The matrix. NULL when the text is NULL or no JSON, or matrix_from_json() refuses what it says.
 */
struct matrix* matrix_unserialize(const char *text);

#endif // MATRIXMATH_SERIALIZER_H

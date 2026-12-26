#ifndef MATRIXMATH_SERIALIZER_H
#define MATRIXMATH_SERIALIZER_H

#include <matrixmath.h>
#include <json.h>

/**
 * @file matrixmath_serializer.h
 * @brief Write vectors and matrices as JSON, and read them back.
 *
 * What holds for all functions:
 *
 * - Every block that they give comes from liballocator. A text goes back with
 *   allocator_free(), a JSON object with json_destroy(), a vector with
 *   vector_destroy() and a matrix with matrix_destroy(); never with free().
 * - The library prints nothing. A function that fails says so with what it returns.
 * - A vector is a JSON array of numbers, and a matrix is an array of its rows. JSON has
 *   no NaN and no infinity (RFC 8259, section 6), so an object that holds one is refused.
 *
 * @see https://www.rfc-editor.org/rfc/rfc8259
 *   RFC 8259, "The JavaScript Object Notation (JSON) Data Interchange Format", 2017.
 */

/**
 * Generates a string representation of the given Vector object.
 *
 * The string is a JSON array, such as [1.5,2]. Every number has the digits it
 * needs to read back exactly the same.
 *
 * @param const struct vector *object
 *   The Vector object to serialize.
 *
 * @return char*
 *   Returns a string containing a representation of the Vector object. The caller
 *   frees it with allocator_free(). Returns NULL when the object is NULL, when an
 *   element is a NaN or an infinity, which JSON cannot write, or when memory runs out.
 */
char *vector_serialize(const struct vector *object);

/**
 * Generates a JSON representation of the given Vector object.
 *
 * This function serializes a Vector object into a JSON format.
 *
 * @param const struct vector *object
 *   The Vector object to serialize.
 *
 * @return struct json*
 *   Returns a JSON object containing a serialized representation of the Vector object,
 *   or NULL when the object is NULL, an element is a NaN or an infinity, or memory
 *   runs out.
 */
struct json *vector_serialize_to_json(const struct vector *object);

/**
 * Serializes a vector to a JSON object.
 *
 * This function takes a pointer to a vector and a key for the JSON object,
 * serializes the vector, and creates a JSON object with the given key
 * and the serialized vector.
 *
 * @param const char *key
 *   Name of the JSON key for the serialized vector.
 * @param const struct vector *object
 *   Pointer to the vector containing the data to serialize.
 *
 * @return struct json*
 *   Returns a pointer to the created JSON object on success, or NULL on failure.
 */
struct json *vector_serialize_to_json_object(const char *key, const struct vector *object);

/**
 * Creates a Vector object from the given serialized data string.
 *
 * Each element is a JSON number, or a string that is one finite number, such as
 * ["1.5","2"], which is how version 1 of this library wrote it.
 *
 * @param const char *data
 *   The serialized string.
 *
 * @return struct vector*
 *   The unserialized Vector object, or NULL when the text is NULL or not a JSON array,
 *   holds no numbers, more than INT_MAX of them or an element that is not a finite
 *   number, or memory runs out.
 */
struct vector *vector_unserialize(const char *data);

/**
 * Unserializes a JSON object into a vector object.
 *
 * The caller keeps the JSON object: this function never frees it, and the caller
 * destroys it once, whether the call succeeds or fails.
 *
 * @param struct json *jobject
 *   Pointer to the JSON object representing the vector.
 *
 * @return struct vector*
 *   Returns a pointer to the newly created vector object, or NULL when the object
 *   is NULL, is not a JSON array, holds no numbers, more than INT_MAX of them or an
 *   element that is not a finite number, or memory runs out.
 */
struct vector *vector_unserialize_from_json_object(struct json *jobject);

/**
 * Finds and unserializes a vector from a JSON object.
 *
 * This function retrieves a vector from the JSON object based on the provided key.
 *
 * The caller keeps the JSON object: this function never frees it or any node in
 * it, and the caller destroys it once, whether the call succeeds or fails.
 *
 * @param const char *key
 *   Key of the vector to find in the JSON object.
 * @param struct json *json_object
 *   Pointer to the JSON object containing the vectors.
 *
 * @return struct vector*
 *   Pointer to the unserialized vector, or NULL when the key is not found, or its
 *   value is one that vector_unserialize_from_json_object() refuses.
 */
struct vector *vector_get_and_unserialize_from_json_object(const char *key, struct json *json_object);

/**
 * Retrieves and unserializes a vector from a JSON object, then sets it to the destination vector.
 *
 * This function retrieves a vector from the JSON object, unserializes it, and copies its contents
 * to the destination vector.
 *
 * The caller keeps the JSON object: this function never frees it, and the caller
 * destroys it once, whether the call succeeds or fails.
 *
 * @param struct vector *destination
 *   Pointer to the destination vector where the unserialized data will be stored.
 * @param const char *key
 *   Key of the vector to find in the JSON object.
 * @param struct json *json_object
 *   Pointer to the JSON object containing the vectors.
 *
 * @return int
 *   Returns 0 if successful, otherwise 1 if an error occurred.
 */
int vector_set_from_json_object(struct vector *destination, const char *key, struct json *json_object);

/**
 * Generates a string representation of the given Matrix object.
 *
 * The string is a JSON array of rows, such as [[1.5,2],[3,4]]. Every number has the digits it
 * needs to read back exactly the same.
 *
 * @param const struct matrix *object
 *   The Matrix object to serialize.
 *
 * @return char*
 *   Returns a string containing a representation of the Matrix object. The caller
 *   frees it with allocator_free(). Returns NULL when the object is NULL, when an
 *   element is a NaN or an infinity, which JSON cannot write, or when memory runs out.
 */
char *matrix_serialize(const struct matrix *object);

/**
 * Generates a JSON representation of the given Matrix object.
 *
 * This function serializes a Matrix object into a JSON format.
 *
 * @param const struct matrix *object
 *   The Matrix object to serialize.
 *
 * @return struct json*
 *   Returns a JSON object containing a serialized representation of the Matrix object,
 *   or NULL when the object is NULL, an element is a NaN or an infinity, or memory
 *   runs out.
 */
struct json *matrix_serialize_to_json(const struct matrix *object);

/**
 * Serializes a matrix to a JSON object.
 *
 * This function takes a pointer to a matrix and a key for the JSON object,
 * serializes the matrix, and creates a JSON object with the given key
 * and the serialized matrix.
 *
 * @param const char *key
 *   Name of the JSON key for the serialized matrix.
 * @param const struct matrix *object
 *   Pointer to the matrix containing the data to serialize.
 *
 * @return struct json*
 *   Returns a pointer to the created JSON object on success, or NULL on failure.
 */
struct json *matrix_serialize_to_json_object(const char *key, const struct matrix *object);

/**
 * Creates a Matrix object object from the given serialized data string.
 *
 * Each element is a JSON number, or a string that is one finite number, such as
 * [["1.5","2"]], which is how version 1 of this library wrote it.
 *
 * @param const char *data
 *   The serialized string.
 *
 * @return struct matrix*
 *   The unserialized Matrix object, or NULL when the text is NULL or not a JSON array
 *   of rows, a row is empty or differs in length from the others, there are more than
 *   INT_MAX rows, columns or elements, an element is not a finite number, or memory
 *   runs out.
 */
struct matrix *matrix_unserialize(const char *data);

/**
 * Unserializes a JSON object into a matrix object.
 *
 * The caller keeps the JSON object: this function never frees it, and the caller
 * destroys it once, whether the call succeeds or fails.
 *
 * @param struct json *jobject
 *   Pointer to the JSON object representing the matrix.
 *
 * @return struct matrix*
 *   Returns a pointer to the newly created matrix object, or NULL when the object
 *   is NULL, is not a JSON array of rows, a row is empty or differs in length from
 *   the others, there are more than INT_MAX rows, columns or elements, an element is
 *   not a finite number, or memory runs out.
 */
struct matrix *matrix_unserialize_from_json_object(struct json *jobject);

/**
 * Finds and unserializes a matrix from a JSON object.
 *
 * This function retrieves a matrix from the JSON object based on the provided key.
 *
 * The caller keeps the JSON object: this function never frees it or any node in
 * it, and the caller destroys it once, whether the call succeeds or fails.
 *
 * @param const char *key
 *   Key of the matrix to find in the JSON object.
 * @param struct json *json_object
 *   Pointer to the JSON object containing the matrices.
 *
 * @return struct matrix*
 *   Pointer to the unserialized matrix, or NULL when the key is not found, or its
 *   value is one that matrix_unserialize_from_json_object() refuses.
 */
struct matrix *matrix_get_and_unserialize_from_json_object(const char *key, struct json *json_object);

/**
 * Retrieves and unserializes a matrix from a JSON object, then sets it to the destination matrix.
 *
 * This function retrieves a matrix from the JSON object, unserializes it, and copies its contents
 * to the destination matrix.
 *
 * The caller keeps the JSON object: this function never frees it, and the caller
 * destroys it once, whether the call succeeds or fails.
 *
 * @param struct matrix *destination
 *   Pointer to the destination matrix where the unserialized data will be stored.
 * @param const char *key
 *   Key of the matrix to find in the JSON object.
 * @param struct json *json_object
 *   Pointer to the JSON object containing the matrices.
 *
 * @return int
 *   Returns 0 if successful, otherwise 1 if an error occurred.
 */
int matrix_set_from_json_object(struct matrix *destination, const char *key, struct json *json_object);

#endif // MATRIXMATH_SERIALIZER_H

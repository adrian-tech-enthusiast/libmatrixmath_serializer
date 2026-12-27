/**
 * @file json_numbers.h
 * @brief A list of numbers as a JSON array. A vector is one such list, and each row of a matrix is one.
 */
#ifndef JSON_NUMBERS_H
#define JSON_NUMBERS_H

#include <json.h>

/**
 * Create a JSON array of numbers.
 *
 * @param const double *values
 *   The numbers.
 * @param int count
 *   How many there are. Without any, the array is empty.
 *
 * @return struct json*
 *   The array, which json_destroy() frees. NULL when a number is a NaN or an infinity,
 *   which JSON can't write (RFC 8259, section 6), or without memory.
 */
struct json *matrix_internal_numbers_to_json(const double *values, int count);

/**
 * Read a list of numbers.
 *
 * @param struct json *first
 *   The first member of the list.
 * @param double *values
 *   The place for the numbers, with room for each member.
 *
 * @return int
 *   0 on success, and 1 at the first member that isn't a number. The places before it are
 *   written then.
 */
int matrix_internal_numbers_from_json(struct json *first, double *values);

/**
 * Turn one member of a list into a double.
 *
 * A string is accepted when all of it is one finite number, so the files of version 1 still
 * load. "12abc", " 12", "nan" and an empty string are refused.
 *
 * @param struct json *member
 *   The member.
 * @param double *value
 *   The place for the number. It changes on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, or when the member is no finite number: also a
 *   null, a boolean, an array or an object.
 */
int matrix_internal_number_from_json(struct json *member, double *value);

/**
 * Count the members of a list.
 *
 * A vector and a matrix count in int, so a longer list has no place in them.
 *
 * @param struct json *first
 *   The first member, or NULL for an empty list.
 * @param int *count
 *   The place for the number of members. It changes on success only.
 *
 * @return int
 *   0 on success. 1 when there are more members than INT_MAX, or when count is NULL.
 */
int matrix_internal_count_members(struct json *first, int *count);

/**
 * Count the members of a JSON array that has at least one.
 *
 * A vector needs a value, and a matrix a row and a column.
 *
 * @param struct json *array
 *   The node, or NULL.
 * @param int *count
 *   The place for the number of members. It changes on success only.
 *
 * @return int
 *   0 on success. 1 when the node is missing, isn't an array, is empty, or has more
 *   members than INT_MAX.
 */
int matrix_internal_count_array(struct json *array, int *count);

#endif // JSON_NUMBERS_H

#ifndef JSON_MEMBER_H
#define JSON_MEMBER_H

#include <json.h>

/**
 * Turns one member of a serialized vector or matrix into a double.
 *
 * A JSON number is taken as it is, unless it holds a NaN or an infinity,
 * which JSON cannot write (RFC 8259, section 6). A string is accepted
 * only when all of it is one finite number, so the files written by
 * version 1 still load: an empty string, a partly numeric one such as
 * "12abc", one with a space around the number, and one holding a
 * non-finite value such as "nan" all fail. Anything else fails too: a
 * null, a boolean, an array or an object nested where a number belongs.
 *
 * @param struct json *member
 *   The JSON member to read.
 * @param double *value
 *   Where to store the double, on success.
 *
 * @return int
 *   Returns 0 when the member is a number this function read, and 1
 *   otherwise.
 */
int matrix_json_member_to_double(struct json *member, double *value);

/**
 * Counts the members of a JSON array, for a vector or a matrix that holds them.
 *
 * A vector and a matrix count in int, so an array with more members than an int
 * can say has no place in either.
 *
 * @param struct json *first
 *   The first member of the array; NULL for an empty one.
 * @param int *count
 *   Where to store the number of members, on success.
 *
 * @return int
 *   Returns 0 on success, and 1 when there are more members than INT_MAX or
 *   when count is NULL.
 */
int matrix_json_members_count(struct json *first, int *count);

#endif // JSON_MEMBER_H

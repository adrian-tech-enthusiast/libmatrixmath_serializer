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
int json_member_to_double(struct json *member, double *value);

#endif /* JSON_MEMBER_H */

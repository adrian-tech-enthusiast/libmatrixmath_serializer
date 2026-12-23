#include <limits.h>
#include <math.h>
#include <allocator.h>
#include <strutils.h>
#include "json_member.h"

/**
 * Turns a JSON number member into a double.
 *
 * The number is taken as it is, unless it is not finite: JSON has no NaN
 * or infinity (RFC 8259, section 6), so a number holding one is refused.
 * Decoded text cannot hold one, but the readers are public and take an
 * in-memory tree, which can.
 *
 * @param struct json *member
 *   The JSON member, of type JSON_NUMBER.
 * @param double *value
 *   Where to store the double, on success.
 *
 * @return int
 *   Returns 0 on success, and 1 when the member holds no value or a value
 *   that is not finite.
 */
static int json_number_member_to_double(struct json *member, double *value) {
  // A number without a value fails, as any other invalid node does.
  if (member->value == NULL) {
    return 1;
  }
  // Read the number through libjson's own accessor.
  double stored_value = json_value_to_double(member->value);
  // A non-finite number cannot be written to JSON, so it is refused here.
  if (isfinite(stored_value) == 0) {
    return 1;
  }
  *value = stored_value;
  return 0;
}

/**
 * Turns a JSON string member into a double.
 *
 * The string is accepted only when all of it is one finite number, so the
 * files written by version 1 still load. libstr's st_extract_double()
 * reads the run of numeric characters, and refuses a run that is not one
 * number, such as "1.2.3" or "-", and one that overflows a double, such
 * as "1e999"; a string holding "nan" or "inf" has no numeric run at all,
 * because their characters are not numeric. On top of that, the run must
 * reach the end of the string, so a space or any text around the number
 * fails the read too.
 *
 * @param struct json *member
 *   The JSON member, of type JSON_STRING.
 * @param double *value
 *   Where to store the double, on success.
 *
 * @return int
 *   Returns 0 on success, and 1 when the string is not one finite number.
 */
static int json_string_member_to_double(struct json *member, double *value) {
  // A string without a value fails, as any other invalid node does.
  if (member->value == NULL) {
    return 1;
  }
  // The tokenizer reads the string in place: it does not own it, and
  // st_destroy() frees the instance only.
  struct string_tokenizer *tokenizer = st_create(member->value);
  if (tokenizer == NULL) {
    // An empty string holds no number: st_create() refuses it.
    return 1;
  }
  // Read the run of numeric characters as one number; a run that is not
  // one number, or that overflows a double, returns NULL.
  double *extracted_value = st_extract_double(tokenizer);
  if (extracted_value == NULL) {
    st_destroy(tokenizer);
    return 1;
  }
  // The scan leaves the position on the run's last character; the whole
  // string is the number only when that is the string's last character,
  // so any character around the number fails the read.
  size_t last_position = tokenizer->length - 1;
  int string_is_the_number = (tokenizer->position == last_position);
  double stored_value = *extracted_value;
  // Free the tokenizer and the extracted value: this function owns both.
  st_destroy(tokenizer);
  allocator_free(extracted_value);
  if (string_is_the_number == 0) {
    return 1;
  }
  *value = stored_value;
  return 0;
}

/** {@inheritdoc} */
int json_member_to_double(struct json *member, double *value) {
  // Validate the pointers at the entry.
  if (member == NULL || value == NULL) {
    return 1;
  }
  // A JSON number is taken as it is.
  if (member->type == JSON_NUMBER) {
    return json_number_member_to_double(member, value);
  }
  // A string is accepted only when all of it is one finite number.
  if (member->type == JSON_STRING) {
    return json_string_member_to_double(member, value);
  }
  // Anything else fails: a null, a boolean, an array or an object nested
  // where a number belongs.
  return 1;
}

/** {@inheritdoc} */
int json_members_count(struct json *first, int *count) {
  // Validate the pointer at the entry.
  if (count == NULL) {
    return 1;
  }
  int members_seen = 0;
  for (struct json *member = first; member != NULL; member = member->next) {
    // Stop before the count goes over what an int can say.
    if (members_seen == INT_MAX) {
      return 1;
    }
    members_seen++;
  }
  *count = members_seen;
  return 0;
}

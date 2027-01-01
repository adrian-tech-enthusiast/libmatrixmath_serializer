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
 * @file refusal.c
 * @brief Say why an array is refused, in the struct that libjson has for it.
 */

#include <stddef.h>
#include <stdio.h>
#include <json_status_codes.h>
#include "refusal.h"

/**
 * The room for a text without the number of its row.
 */
#define TEXT_SIZE 128

/**
 * What the functions below assume: a text fits into a reason with the number of its row in front,
 * also with the largest number. A libjson with a smaller room stops the compiler here.
 */
_Static_assert(sizeof("row 18446744073709551615: ") + TEXT_SIZE <= JSON_REASON_SIZE, "the reason of libjson has no room for a text and the number of its row");

/** {@inheritdoc} */
void serializer_internal_refuse(struct json_error *reason, enum json_status status, size_t row, const char *text) {
  *reason = (struct json_error){.status = status};
  if (row == 0) {
    (void)snprintf(reason->reason, sizeof(reason->reason), "%s", text); // It always fits.
    return;
  }
  (void)snprintf(reason->reason, sizeof(reason->reason), "row %zu: %s", row, text); // It always fits.
}

/** {@inheritdoc} */
void serializer_internal_refuse_count(struct json_error *reason, size_t row, size_t count, size_t needed_count, const char *items) {
  char text[TEXT_SIZE];
  (void)snprintf(text, sizeof(text), "the number of %s is %zu, and %zu is needed", items, count, needed_count); // It always fits.
  enum json_status status = (count < needed_count) ? JSON_TOO_SMALL : JSON_TOO_LARGE;
  serializer_internal_refuse(reason, status, row, text);
}

/** {@inheritdoc} */
void serializer_internal_refuse_without_memory(struct json_error *reason) {
  serializer_internal_refuse(reason, JSON_NO_MEMORY, 0, "the memory is missing");
}

/** {@inheritdoc} */
void serializer_internal_give_reason(const struct json_error *reason, struct json_error *error_out) {
  if (error_out != NULL) {
    *error_out = *reason;
  }
}

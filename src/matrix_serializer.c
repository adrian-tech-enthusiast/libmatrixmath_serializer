/**
 * @file matrix_serializer.c
 * @brief A matrix as JSON: an array of its rows, each of them an array of numbers. First as a node, then
 *   as a text, then as a member with a key.
 */

#include <stddef.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"

/** {@inheritdoc} */
struct json *matrix_serialize_to_json(const struct matrix *object) {
  if (object == NULL) {
    return NULL;
  }
  struct json *rows = json_array();
  if (rows == NULL) {
    return NULL;
  }
  for (int i = 0; i < object->rows; i++) {
    // The values of a row stand one after the other.
    const double *values = matrix_get(object, i, 0);
    struct json *row = matrix_internal_numbers_to_json(values, object->columns);
    if (row == NULL) {
      json_destroy(rows);
      return NULL;
    }
    // An array takes every value without a key, so the call can't fail.
    (void)json_push(rows, row);
  }
  return rows;
}

/**
 * Tell whether every row has the same number of values.
 *
 * @param struct json *first_row
 *   The first row of the matrix.
 * @param int column_count
 *   The number of values that each row needs, at least 1.
 *
 * @return int
 *   1 when each row is a JSON array with as many members. Otherwise 0.
 */
static int rows_have_columns(struct json *first_row, int column_count) {
  for (struct json *row = first_row; row != NULL; row = row->next) {
    int count = 0;
    if (matrix_internal_count_array(row, &count) != 0 || count != column_count) {
      return 0;
    }
  }
  return 1;
}

/**
 * Read the rows into a matrix of their size.
 *
 * @param struct json *first_row
 *   The first row.
 * @param struct matrix *object
 *   The matrix.
 *
 * @return int
 *   0 on success, and 1 at the first member that isn't a number.
 */
static int read_rows(struct json *first_row, struct matrix *object) {
  int row_index = 0;
  for (struct json *row = first_row; row != NULL; row = row->next) {
    double *values = matrix_get(object, row_index, 0);
    if (matrix_internal_numbers_from_json(row->value, values) != 0) {
      return 1;
    }
    row_index++;
  }
  return 0;
}

/** {@inheritdoc} */
struct matrix *matrix_unserialize_from_json_object(struct json *jobject) {
  int row_count = 0;
  if (matrix_internal_count_array(jobject, &row_count) != 0) {
    return NULL;
  }
  // The first row says how many columns there are.
  struct json *first_row = jobject->value;
  int column_count = 0;
  if (matrix_internal_count_array(first_row, &column_count) != 0 || !rows_have_columns(first_row, column_count)) {
    return NULL;
  }
  struct matrix *matrix_object = matrix_create(row_count, column_count);
  if (matrix_object == NULL) {
    return NULL;
  }
  if (read_rows(first_row, matrix_object) != 0) {
    matrix_destroy(matrix_object);
    return NULL;
  }
  return matrix_object;
}

/** {@inheritdoc} */
char *matrix_serialize(const struct matrix *object) {
  struct json *rows = matrix_serialize_to_json(object);
  if (rows == NULL) {
    return NULL;
  }
  char *text = json_encode(rows);
  json_destroy(rows);
  return text;
}

/** {@inheritdoc} */
struct matrix *matrix_unserialize(const char *data) {
  if (data == NULL) {
    return NULL;
  }
  struct json *rows = json_decode(data);
  if (rows == NULL) {
    return NULL;
  }
  struct matrix *matrix_object = matrix_unserialize_from_json_object(rows);
  json_destroy(rows);
  return matrix_object;
}

/** {@inheritdoc} */
struct json *matrix_serialize_to_json_object(const char *key, const struct matrix *object) {
  struct json *rows = matrix_serialize_to_json(object);
  if (rows == NULL) {
    return NULL;
  }
  struct json *member = json_object(key, rows);
  if (member == NULL) {
    json_destroy(rows);
    return NULL;
  }
  return member;
}

/** {@inheritdoc} */
struct matrix *matrix_get_and_unserialize_from_json_object(const char *key, struct json *json_object) {
  struct json *rows = json_get_array(json_object, key);
  if (rows == NULL) {
    return NULL;
  }
  return matrix_unserialize_from_json_object(rows);
}

/** {@inheritdoc} */
int matrix_set_from_json_object(struct matrix *destination, const char *key, struct json *json_object) {
  struct matrix *source = matrix_get_and_unserialize_from_json_object(key, json_object);
  if (source == NULL) {
    return 1;
  }
  int status = matrix_copy(source, destination);
  matrix_destroy(source);
  return status;
}

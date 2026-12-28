/**
 * @file matrix_serializer.c
 * @brief A matrix as JSON: an array of its rows, each of them an array of numbers. First as a node,
 *   then as a text.
 */

#include <stddef.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_numbers.h"

/** {@inheritdoc} */
struct json* matrix_to_json(const struct matrix *matrix) {
  // libmatrixmath gives no place in a matrix without values, as it creates none for the reader.
  if (matrix_get(matrix, 0, 0) == NULL) {
    return NULL;
  }
  struct json *array = json_array();
  int status = 0;
  for (int i = 0; i < matrix->rows && status == 0; i++) {
    // The values of a row stand one after the other.
    const double *values = matrix_get(matrix, i, 0);
    struct json *row = matrix_internal_numbers_to_json(values, matrix->columns);
    status = json_array_add(array, row);
  }
  if (status != 0) {
    json_destroy(array);
    return NULL;
  }
  return array;
}

/**
 * Tell whether every row has the same number of elements.
 *
 * @param const struct json *first_row
 *   The first row of the matrix, or NULL when there is none.
 * @param int column_count
 *   The number that each row needs.
 *
 * @return int
 *   1 when each row has as many elements. Otherwise 0.
 */
static int rows_have_columns(const struct json *first_row, int column_count) {
  for (const struct json *row = first_row; row != NULL; row = json_next(row)) {
    if (matrix_internal_count_elements(row) != column_count) {
      return 0;
    }
  }
  return 1;
}

/**
 * Read the rows into a matrix of their size.
 *
 * @param const struct json *first_row
 *   The first row.
 * @param const struct matrix *matrix
 *   The matrix. Its values are written, and its size stays, so the struct is const.
 *
 * @return int
 *   0 on success, and 1 at the first element that is no number.
 */
static int read_rows(const struct json *first_row, const struct matrix *matrix) {
  int index = 0;
  for (const struct json *row = first_row; row != NULL; row = json_next(row)) {
    double *values = matrix_get(matrix, index, 0);
    if (matrix_internal_numbers_from_json(row, values) != 0) {
      return 1;
    }
    index++;
  }
  return 0;
}

/** {@inheritdoc} */
struct matrix* matrix_from_json(const struct json *array) {
  int row_count = matrix_internal_count_elements(array);

  // The first row says how many columns there are.
  const struct json *first_row = json_first_child(array);
  int column_count = matrix_internal_count_elements(first_row);
  if (!rows_have_columns(first_row, column_count)) {
    return NULL;
  }
  struct matrix *matrix = matrix_create(row_count, column_count);
  if (matrix == NULL) {
    return NULL;
  }
  if (read_rows(first_row, matrix) != 0) {
    matrix_destroy(matrix);
    return NULL;
  }
  return matrix;
}

/** {@inheritdoc} */
char* matrix_serialize(const struct matrix *matrix) {
  struct json *array = matrix_to_json(matrix);
  char *text = json_encode(array);
  json_destroy(array);
  return text;
}

/** {@inheritdoc} */
struct matrix* matrix_unserialize(const char *text) {
  struct json *array = json_decode(text);
  struct matrix *matrix = matrix_from_json(array);
  json_destroy(array);
  return matrix;
}

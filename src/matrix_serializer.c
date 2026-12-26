#include <stddef.h>
#include <math.h>
#include <json.h>
#include "../include/matrixmath_serializer.h"
#include "json_member.h"

/** {@inheritdoc} */
char *matrix_serialize(const struct matrix *object) {
  // Generates a JSON representation of the given Matrix object.
  struct json *jobject = matrix_serialize_to_json(object);
  if (jobject == NULL) {
    return NULL;
  }
  // Encode the JSON Matrix representation into a string.
  char *json_string = json_encode(jobject);
  // Clean up JSON Matrix object after encoding.
  json_destroy(jobject);
  // Returning the JSON string.
  return json_string;
}

/** {@inheritdoc} */
struct json *matrix_serialize_to_json(const struct matrix *object) {
  // Check if NULL matrix object passed for serialization.
  if (object == NULL) {
    return NULL;
  }
  // Create JSON array jobject.
  struct json *jobject = json_array();
  if (jobject == NULL) {
    return NULL;
  }
  // Fill the jobject with matrix values.
  struct json *jvalue;
  for (int j = 0; j < object->rows; j++) {
    struct json *row_items = json_array();
    if (row_items == NULL) {
      json_destroy(jobject);
      return NULL;
    }
    for (int k = 0; k < object->columns; k++) {
      // Each position is inside the matrix, so there is always a value.
      const double *dvalue = matrix_get(object, j, k);
      // JSON has no NaN or infinity (RFC 8259, section 6): a non-finite
      // element cannot be written, and the call fails.
      if (isfinite(*dvalue) == 0) {
        json_destroy(row_items);
        json_destroy(jobject);
        return NULL;
      }
      // Write the element as a JSON number, with every digit it needs.
      jvalue = json_number(*dvalue);
      if (jvalue == NULL) {
        json_destroy(row_items);
        json_destroy(jobject);
        return NULL;
      }
      // An array takes every value without a key, so the call can't fail.
      (void)json_push(row_items, jvalue);
    }
    // A row has no key either.
    (void)json_push(jobject, row_items);
  }
  // Returning the JSON object.
  return jobject;
}

/** {@inheritdoc} */
struct json *matrix_serialize_to_json_object(const char *key, const struct matrix *object) {
  // Serialize the matrix to JSON.
  struct json *jmatrix = matrix_serialize_to_json(object);
  if (jmatrix == NULL) {
    return NULL;
  }
  // Create a JSON object with the given key and serialized matrix.
  struct json *jobject = json_object(key, jmatrix);
  if (jobject == NULL) {
    json_destroy(jmatrix);
    return NULL;
  }
  // Return the JSON object.
  return jobject;
}

/**
 * Measures the rows of a matrix read from a JSON array.
 *
 * Counts the rows, and checks every row is a JSON array holding the same
 * number of members: a matrix needs at least one row and one column, and
 * its rows must all be the same width. The members themselves are read
 * later, by matrix_fill_from_json().
 *
 * @param struct json *rows
 *   The chain of the matrix's row members.
 * @param int *row_count
 *   Where to store the number of rows, on success.
 * @param int *column_count
 *   Where to store the number of columns, on success.
 *
 * @return int
 *   Returns 0 when every row is a JSON array of the same width, of at
 *   least one member, and 1 otherwise, also when there are more rows or
 *   columns than INT_MAX.
 */
static int matrix_rows_measure(struct json *rows, int *row_count, int *column_count) {
  int rows_seen = 0;
  if (matrix_json_members_count(rows, &rows_seen) != 0) {
    return 1;
  }
  int columns_seen = 0;
  for (struct json *row = rows; row != NULL; row = row->next) {
    // A row that is not a JSON array is not a row of numbers.
    if (row->type != JSON_ARRAY) {
      return 1;
    }
    // Count the members of the row.
    int row_columns = 0;
    if (matrix_json_members_count(row->value, &row_columns) != 0) {
      return 1;
    }
    // A row without members would give a matrix without columns.
    if (row_columns == 0) {
      return 1;
    }
    // The first row sets the width; every other row must match it.
    if (row == rows) {
      columns_seen = row_columns;
    } else if (row_columns != columns_seen) {
      return 1;
    } else {
      // This row is as wide as the first one.
    }
  }
  *row_count = rows_seen;
  *column_count = columns_seen;
  return 0;
}

/**
 * Fills a matrix from the JSON array of its rows.
 *
 * Turns every member of every row into a double and stores it at the
 * matching position; the caller has measured the array, so every row is a
 * JSON array of the matrix's width. A member that is not a number fails
 * the whole fill.
 *
 * @param struct json *rows
 *   The chain of the matrix's row members.
 * @param struct matrix *object
 *   The matrix to fill, with the array's shape.
 *
 * @return int
 *   Returns 0 when every member was read, and 1 on the first member that
 *   is not a number.
 */
static int matrix_fill_from_json(struct json *rows, struct matrix *object) {
  int row_index = 0;
  for (struct json *row = rows; row != NULL; row = row->next) {
    int column_index = 0;
    for (struct json *member = row->value; member != NULL; member = member->next) {
      double numeric_value = 0.0;
      if (matrix_json_member_to_double(member, &numeric_value) != 0) {
        return 1;
      }
      // Add the double value to the matrix object. The caller measured the rows,
      // so the position is inside the matrix, and the call can't fail.
      (void)matrix_set(object, row_index, column_index, numeric_value);
      // Increment the column index.
      column_index++;
    }
    // Increment the row index.
    row_index++;
  }
  return 0;
}

/** {@inheritdoc} */
struct matrix *matrix_unserialize_from_json_object(struct json *jobject) {
  // Validates the input.
  if (jobject == NULL) {
    return NULL;
  }
  // Check if the data passed is a JSON array.
  if (jobject->type != JSON_ARRAY) {
    return NULL;
  }
  // The rows of the matrix: the members of the array. An empty array holds
  // no row, and a matrix needs at least one.
  struct json *current = jobject->value;
  if (current == NULL) {
    return NULL;
  }
  // Measure the array: count the rows, and check every row is a JSON array
  // holding the same number of members, at least one.
  int rows = 0;
  int columns = 0;
  if (matrix_rows_measure(current, &rows, &columns) != 0) {
    return NULL;
  }
  // Create the matrix.
  struct matrix *matrix_object = matrix_create(rows, columns);
  if (matrix_object == NULL) {
    return NULL;
  }
  // Fill the matrix member by member. A member that is not a number fails
  // the whole call: free the partly filled matrix.
  if (matrix_fill_from_json(current, matrix_object) != 0) {
    matrix_destroy(matrix_object);
    return NULL;
  }
  // Return the matrix object.
  return matrix_object;
}

/** {@inheritdoc} */
struct matrix *matrix_unserialize(const char *data) {
  // Check if NULL JSON data passed for unserialization.
  if (data == NULL) {
    return NULL;
  }
  // Decodes the given JSON array string.
  struct json *jobject = json_decode(data);
  if (jobject == NULL) {
    return NULL;
  }
  // The decoded object is only needed here, so it is freed whatever the result.
  struct matrix *matrix_object = matrix_unserialize_from_json_object(jobject);
  json_destroy(jobject);
  return matrix_object;
}

/** {@inheritdoc} */
struct matrix *matrix_get_and_unserialize_from_json_object(const char *key, struct json *json_object) {
  // Get the JSON array associated with the key.
  struct json *rows = json_get_array(json_object, key);
  if (rows == NULL) {
    return NULL;
  }
  // Return the unserialized matrix object.
  return matrix_unserialize_from_json_object(rows);
}

/** {@inheritdoc} */
int matrix_set_from_json_object(struct matrix *destination, const char *key, struct json *json_object) {
  // Retrieve and unserialize the matrix from the JSON object.
  struct matrix *source = matrix_get_and_unserialize_from_json_object(key, json_object);
  if (source == NULL) {
    return 1;
  }
  // Try to copy the source matrix into the destination matrix.
  if (matrix_copy(source, destination) == 1) {
    matrix_destroy(source);
    return 1;
  }
  // Free memory.
  matrix_destroy(source);
  // Operation successfully completed.
  return 0;
}

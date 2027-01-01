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
 * @file nodes_unit_tests.c
 * @brief The tests with nodes of a larger JSON tree.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <json_find.h>
#include <json_status_codes.h>
#include <json_text.h>
#include <json_tree.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "nodes_unit_tests.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * The text of the tree: a vector whose key has a point, and a matrix.
 */
static const char tree_text[] = "{\"a.b\":[1.5,-2.5,0.25],\"m\":[[1,2,3],[4,5,6]]}";

/**
 * The values of the vector.
 */
static double vector_values[] = {1.5, -2.5, 0.25};

/**
 * The values of the matrix, row by row.
 */
static double matrix_values[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};

/**
 * Read both members of a tree, and compare their values.
 *
 * @param const struct json *tree
 *   The tree.
 * @param const char *reading
 *   Which reading it is.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_read_members(const struct json *tree, const char *reading) {
  char name[NAME_SIZE];
  const struct json *vector_node = json_find(tree, "a.b");
  struct vector *vector = vector_from_json(vector_node, NULL);
  bool is_vector = vector != NULL && vector->count == 3;
  size_t failure_count = unit_test_report(reading, "gives a vector of 3 values", is_vector);
  if (is_vector) {
    (void)snprintf(name, sizeof(name), "%s: the values of the vector", reading); // Each name fits, here and below.
    failure_count += unit_test_identical(name, vector->items, vector_values, 3);
  }
  vector_destroy(&vector);

  const struct json *matrix_node = json_find(tree, "m");
  struct matrix *matrix = matrix_from_json(matrix_node, NULL);
  bool is_matrix = matrix != NULL && matrix->row_count == 2 && matrix->column_count == 3;
  failure_count += unit_test_report(reading, "gives a matrix of 2 rows and 3 columns", is_matrix);
  if (is_matrix) {
    (void)snprintf(name, sizeof(name), "%s: the values of the matrix", reading);
    failure_count += unit_test_identical(name, matrix->items, matrix_values, 6);
  }
  matrix_destroy(&matrix);
  return failure_count;
}

/**
 * Check a tree that a program builds of a vector and a matrix.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_written_members(void) {
  const struct vector vector = {.items = vector_values, .count = 3};
  const struct matrix matrix = {.items = matrix_values, .row_count = 2, .column_count = 3};
  struct json *tree = json_object();
  struct json *vector_node = vector_to_json(&vector);
  json_object_add(tree, "a.b", vector_node);
  struct json *matrix_node = matrix_to_json(&matrix);
  json_object_add(tree, "m", matrix_node);
  char *text = json_encode(tree, NULL);
  size_t failure_count = unit_test_text("a tree of both", text, tree_text);

  // The same tree, which never was a text, has its numbers in one node for each row.
  failure_count += check_read_members(tree, "the tree that was never a text");

  // What can't be written has no node, and the object remembers it.
  struct json *missing_node = vector_to_json(NULL);
  json_object_add(tree, "missing", missing_node);
  struct json_error error;
  char *missing_text = json_encode(tree, &error);
  failure_count += unit_test_report("json_encode()", "refuses a tree with a missing vector", missing_text == NULL && error.status == JSON_NO_MEMORY);
  allocator_free(missing_text);
  allocator_free(text);
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check that a node that is missing or is something else is refused.
 *
 * @param const struct json *tree
 *   The tree.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_other_nodes(const struct json *tree) {
  struct json_error error;
  const struct json *missing_node = json_find(tree, "missing");
  struct vector *vector = vector_from_json(missing_node, &error);
  size_t failure_count = unit_test_report("vector_from_json()", "refuses a member that isn't there", vector == NULL && error.status == JSON_BAD_ARGUMENT);
  vector_destroy(&vector);
  struct matrix *matrix = matrix_from_json(missing_node, &error);
  failure_count += unit_test_report("matrix_from_json()", "refuses a member that isn't there", matrix == NULL && error.status == JSON_BAD_ARGUMENT);
  matrix_destroy(&matrix);
  vector = vector_from_json(tree, &error);
  failure_count += unit_test_report("vector_from_json()", "refuses the object itself", vector == NULL && error.status == JSON_WRONG_TYPE);
  vector_destroy(&vector);
  matrix = matrix_from_json(tree, &error);
  failure_count += unit_test_report("matrix_from_json()", "refuses the object itself", matrix == NULL && error.status == JSON_WRONG_TYPE);
  matrix_destroy(&matrix);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_nodes_unit_tests(void) {
  size_t failure_count = check_written_members();
  struct json *tree = json_decode(tree_text, NULL);

  // Twice, because a reader that changed the tree would show in the second round.
  failure_count += check_read_members(tree, "the first reading");
  failure_count += check_read_members(tree, "the second reading");
  failure_count += check_other_nodes(tree);
  char *text = json_encode(tree, NULL);
  failure_count += unit_test_text("the tree after all readers", text, tree_text);
  allocator_free(text);
  json_destroy(&tree);
  return failure_count;
}

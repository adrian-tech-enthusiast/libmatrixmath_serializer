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

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <test.h>
#include "../include/matrixmath_serializer.h"
#include "../src/json_numbers.h"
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
 * Check a tree that a program builds of a vector and a matrix.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_written_members(void) {
  const struct vector vector = {.items = vector_values, .count = 3};
  const struct matrix matrix = {.items = matrix_values, .rows = 2, .columns = 3};
  struct json *tree = json_object();
  struct json *vector_node = vector_to_json(&vector);
  int status = json_object_add(tree, "a.b", vector_node);
  struct json *matrix_node = matrix_to_json(&matrix);
  status += json_object_add(tree, "m", matrix_node);
  int failure_count = unit_test_report("json_object_add()", status == 0, "takes a vector and a matrix");

  // What can't be written has no node, and the object says so.
  struct json *missing_node = vector_to_json(NULL);
  int missing_status = json_object_add(tree, "missing", missing_node);
  failure_count += unit_test_report("json_object_add()", missing_status != 0, "refuses the node of a missing vector");
  char *text = json_encode(tree);
  failure_count += unit_test_text("a tree of both", text, tree_text);
  allocator_free(text);
  json_destroy(tree);
  return failure_count;
}

/**
 * Read both members of a tree, and compare their values.
 *
 * @param const struct json *tree
 *   The tree.
 * @param const char *reading
 *   Which reading it is.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_read_members(const struct json *tree, const char *reading) {
  char name[NAME_SIZE];
  const struct json *vector_node = json_find_node(tree, "a.b", '\0');
  struct vector *vector = vector_from_json(vector_node);
  int is_vector = vector != NULL && vector->count == 3;
  int failure_count = unit_test_report(reading, is_vector, "gives a vector of 3 values");
  if (is_vector != 0) {
    (void)snprintf(name, sizeof(name), "%s: the values of the vector", reading); // Each name fits, here and below.
    failure_count += unit_test_identical(name, vector->items, vector_values, 3);
  }
  vector_destroy(vector);

  const struct json *matrix_node = json_find_node(tree, "m", '\0');
  struct matrix *matrix = matrix_from_json(matrix_node);
  int is_matrix = matrix != NULL && matrix->rows == 2 && matrix->columns == 3;
  failure_count += unit_test_report(reading, is_matrix, "gives a matrix of 2 rows and 3 columns");
  if (is_matrix != 0) {
    (void)snprintf(name, sizeof(name), "%s: the values of the matrix", reading);
    failure_count += unit_test_identical(name, matrix->items, matrix_values, 6);
  }
  matrix_destroy(matrix);
  return failure_count;
}

/**
 * Check that a node that is missing or is something else is refused.
 *
 * @param const struct json *tree
 *   The tree.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_other_nodes(const struct json *tree) {
  const struct json *missing_node = json_find_node(tree, "missing", '\0');
  struct vector *vector = vector_from_json(missing_node);
  int failure_count = unit_test_report("vector_from_json()", vector == NULL, "refuses a member that isn't there");
  vector_destroy(vector);
  struct matrix *matrix = matrix_from_json(missing_node);
  failure_count += unit_test_report("matrix_from_json()", matrix == NULL, "refuses a member that isn't there");
  matrix_destroy(matrix);
  vector = vector_from_json(tree);
  failure_count += unit_test_report("vector_from_json()", vector == NULL, "refuses the object itself");
  vector_destroy(vector);
  matrix = matrix_from_json(tree);
  failure_count += unit_test_report("matrix_from_json()", matrix == NULL, "refuses the object itself");
  matrix_destroy(matrix);
  return failure_count;
}

/**
 * Check the largest count. An array that long would need more than 100 GB.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_counts(void) {
  int count = serializer_internal_count_to_int(0);
  int failure_count = unit_test_report("the count of an array", count == 0, "0 stays 0");
  count = serializer_internal_count_to_int(INT_MAX);
  failure_count += unit_test_report("the count of an array", count == INT_MAX, "INT_MAX stays INT_MAX");
  count = serializer_internal_count_to_int((size_t)INT_MAX + 1);
  failure_count += unit_test_report("the count of an array", count == 0, "one more than INT_MAX is refused");
  count = serializer_internal_count_to_int(SIZE_MAX);
  failure_count += unit_test_report("the count of an array", count == 0, "SIZE_MAX is refused");
  return failure_count;
}

/** {@inheritdoc} */
int run_nodes_unit_tests(void) {
  int failure_count = check_written_members();
  struct json *tree = json_decode(tree_text);

  // Twice, because a reader that changed the tree would show in the second round.
  failure_count += check_read_members(tree, "the first reading");
  failure_count += check_read_members(tree, "the second reading");
  failure_count += check_other_nodes(tree);
  char *text = json_encode(tree);
  failure_count += unit_test_text("the tree after all readers", text, tree_text);
  allocator_free(text);
  json_destroy(tree);
  failure_count += check_counts();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

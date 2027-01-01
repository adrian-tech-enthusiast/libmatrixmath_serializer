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
 * @file main.c
 * @brief The unit tests of libmatrixmath_serializer.
 */

#include <stddef.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "bits_unit_tests.h"
#include "damage_unit_tests.h"
#include "filled_objects_unit_tests.h"
#include "nodes_unit_tests.h"
#include "objects_unit_tests.h"
#include "old_files_unit_tests.h"
#include "reasons_unit_tests.h"
#include "texts_unit_tests.h"

/**
 * Run every group. A group that leaves a block of memory or an open file fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"texts", run_texts_unit_tests, NULL},
    {"the same texts in Spanish", run_spanish_unit_tests, NULL},
    {"texts of earlier versions", run_old_files_unit_tests, NULL},
    {"objects that can't be written", run_objects_unit_tests, NULL},
    {"the bits of numbers", run_bits_unit_tests, NULL},
    {"nodes of a larger tree", run_nodes_unit_tests, NULL},
    {"the reasons for a refusal", run_reasons_unit_tests, NULL},
    {"objects that are filled", run_filled_objects_unit_tests, NULL},
    {"damaged texts", run_damage_unit_tests, NULL},
    {"missing memory", run_allocation_unit_tests, NULL},
  };
  return allocator_counter_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}

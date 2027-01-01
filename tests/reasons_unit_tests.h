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
 * @file reasons_unit_tests.h
 * @brief The tests of the reasons for a refusal.
 */

#ifndef REASONS_UNIT_TESTS_H
#define REASONS_UNIT_TESTS_H

#include <stddef.h>

/**
 * Give the readers arrays that they refuse, and compare the status and the sentence.
 *
 * @return size_t
 *   The number of failures.
 */
size_t run_reasons_unit_tests(void);

#endif // REASONS_UNIT_TESTS_H

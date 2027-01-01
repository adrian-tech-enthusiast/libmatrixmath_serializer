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
 * @file old_files_unit_tests.h
 * @brief The tests of texts that earlier versions wrote.
 */

#ifndef OLD_FILES_UNIT_TESTS_H
#define OLD_FILES_UNIT_TESTS_H

#include <stddef.h>

/**
 * Read what version 4.1.0 and version 1 wrote, and compare the bits.
 *
 * @return size_t
 *   The number of failures.
 */
size_t run_old_files_unit_tests(void);

#endif // OLD_FILES_UNIT_TESTS_H

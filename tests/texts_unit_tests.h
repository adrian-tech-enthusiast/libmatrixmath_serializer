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
 * @file texts_unit_tests.h
 * @brief The tests that read texts, and write again what they got.
 */

#ifndef TEXTS_UNIT_TESTS_H
#define TEXTS_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run them in the language that every program starts with.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_texts_unit_tests(void);

/**
 * Run them in Spanish, where a comma is the decimal sign. They need the language es_ES.utf8.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_spanish_unit_tests(void);

#endif // TEXTS_UNIT_TESTS_H

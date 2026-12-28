/**
 * @file texts_unit_tests.h
 * @brief The tests that read texts, and write again what they got.
 */

#ifndef TEXTS_UNIT_TESTS_H
#define TEXTS_UNIT_TESTS_H

/**
 * Run them in the language that every program starts with.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_texts_unit_tests(void);

/**
 * Run them in Spanish, where a comma is the decimal sign. They need the language es_ES.utf8.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_spanish_unit_tests(void);

#endif // TEXTS_UNIT_TESTS_H

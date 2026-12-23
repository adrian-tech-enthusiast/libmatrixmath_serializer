#ifndef LANGUAGE_UNIT_TESTS_H
#define LANGUAGE_UNIT_TESTS_H

/**
 * Writes and reads numbers in a program that is set to Spanish.
 *
 * Its decimal sign is a comma, and that of JSON is always a point.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_language_unit_tests(void);

#endif // LANGUAGE_UNIT_TESTS_H

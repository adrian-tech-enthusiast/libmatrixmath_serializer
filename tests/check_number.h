/**
 * @file check_number.h
 * @brief A check for one number, for the tests of the vector and of the matrix.
 */

#ifndef CHECK_NUMBER_H
#define CHECK_NUMBER_H

/**
 * Checks one number that a function gave: down to the last digit, and with its sign.
 *
 * @param const char *subject
 *   The function that is tested.
 * @param const char *case_name
 *   Which number it is, without a full stop.
 * @param const double *value
 *   The number, or NULL when the function gave none.
 * @param double expected
 *   What it has to be.
 *
 * @return int
 *   0 when the number is right, otherwise 1.
 */
int check_number(const char *subject, const char *case_name, const double *value, double expected);

#endif // CHECK_NUMBER_H

#ifndef REFUSAL_UNIT_TESTS_H
#define REFUSAL_UNIT_TESTS_H

/**
 * Tests what the functions of both serializers do with a missing argument, a
 * missing key and a destination of another shape, and the JSON object that
 * holds a matrix or a vector under a key.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, EXIT_FAILURE on failure.
 */
int refusal_tests(void);

#endif // REFUSAL_UNIT_TESTS_H

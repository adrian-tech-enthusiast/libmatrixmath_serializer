#ifndef ALLOCATION_UNIT_TESTS_H
#define ALLOCATION_UNIT_TESTS_H

#include <allocator_counter.h>

/**
 * Lets each request for memory of each function fail in turn.
 *
 * After each failure the function reports it, and no block is left.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_allocation_unit_tests(struct allocator_counter *counter);

#endif // ALLOCATION_UNIT_TESTS_H

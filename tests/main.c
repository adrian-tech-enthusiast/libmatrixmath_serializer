#include <stdlib.h>
#include "vector_serializer_unit_tests.h"
#include "matrix_serializer_unit_tests.h"
#include "refusal_unit_tests.h"

/**
 * Main controller function.
 *
 * The tests take no command-line arguments, so main has none.
 *
 * @return int
 *   The constant that represents the exit status.
 */
int main(void) {
  // Run vector serializer tests and check for failure.
  if (vector_serializer_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run matrix serializer tests and check for failure.
  if (matrix_serializer_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Run the tests of refused arguments and check for failure.
  if (refusal_tests() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success response.
  return EXIT_SUCCESS;
}

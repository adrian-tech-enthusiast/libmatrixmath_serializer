#include <stdio.h>
#include <test.h>
#include "check_number.h"

/**
 * Room for the name of a check: the function and the case.
 */
#define NAME_SIZE 200

/** {@inheritdoc} */
int check_number(const char *subject, const char *case_name, const double *value, double expected) {
  if (value == NULL) {
    return unit_test_report(subject, 0, case_name);
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%s: %s", subject, case_name);
  return unit_test_identical(name, value, &expected, 1);
}

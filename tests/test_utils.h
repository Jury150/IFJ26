#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    const char *name;
    bool passed;
    const char *detail;
} TestResult;

/**
 * Vypise tabulku vysledkov testov a vrati 0 pri uspechu celej sady.
 */
int print_test_results(const char *suite_name, const TestResult results[],
                       size_t result_count);

#endif

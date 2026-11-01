#include "test_utils.h"

#include <stdio.h>

#define ANSI_RESET "\033[0m"
#define ANSI_GREEN "\033[32m"
#define ANSI_RED "\033[31m"

int print_test_results(const char *suite_name, const TestResult results[],
                       size_t result_count) {
    size_t failed_count = 0;

    printf("\n%s\n", suite_name);
    printf("%-38s | %-6s | %s\n", "Test", "Result", "Detail");
    printf("---------------------------------------|--------|--------------------\n");

    for (size_t i = 0; i < result_count; ++i) {
        const char *color = results[i].passed ? ANSI_GREEN : ANSI_RED;
        const char *status = results[i].passed ? "PASS" : "FAIL";

        printf("%-38s | %s%-6s%s | %s\n", results[i].name, color, status,
               ANSI_RESET, results[i].detail);

        if (!results[i].passed) {
            ++failed_count;
        }
    }

    printf("\n%zu total, %s%zu passed%s, %s%zu failed%s\n", result_count,
           ANSI_GREEN, result_count - failed_count, ANSI_RESET, ANSI_RED,
           failed_count, ANSI_RESET);

    return failed_count == 0 ? 0 : 1;
}

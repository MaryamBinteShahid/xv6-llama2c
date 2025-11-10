#ifndef TEST_MILESTONE2_H
#define TEST_MILESTONE2_H

#include "kernel/types.h"

// Struct for test results
typedef struct {
    int total;
    int passed;
    int failed;
} TestResult;

// Function declarations
TestResult run_all_math_tests(void);
TestResult run_all_stdlib_tests(void);
TestResult run_all_string_tests(void);
TestResult run_all_milestone2_tests(void);

// Unified milestone runner
TestResult run_all_milestone2_tests(void);

#endif // TEST_MILESTONE2_H

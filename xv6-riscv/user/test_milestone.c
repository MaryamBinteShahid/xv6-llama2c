#include "user.h"
#include "kernel/types.h"
#include "kernel/stat.h"
#include "test_milestone.h"

// Include headers for existing test suites
#include "test_math.c"
#include "test_stdlib.c"
#include "test_string.c"

TestResult run_all_milestone2_tests(void) {
    TestResult total = {0, 0, 0};

    // Call existing test suite runners and combine results
    TestResult res;

    res = run_all_math_tests();
    total.total  += res.total;
    total.passed += res.passed;
    total.failed += res.failed;

    res = run_all_stdlib_tests();
    total.total  += res.total;
    total.passed += res.passed;
    total.failed += res.failed;

    res = run_all_string_tests();
    total.total  += res.total;
    total.passed += res.passed;
    total.failed += res.failed;

    // Print summary
    printf("\n=== Milestone 2 Combined Test Summary ===\n");
    printf("Total tests : %d\n", total.total);
    printf("Passed      : %d\n", total.passed);
    printf("Failed      : %d\n", total.failed);

    if (total.failed == 0)
        printf("🎉 ALL TESTS PASSED! 🎉\n");
    else
        printf("⚠️  SOME TESTS FAILED ⚠️\n");

    return total;
}

// Main entry point
int main(void) {
    run_all_milestone2_tests();
    exit(0);
}

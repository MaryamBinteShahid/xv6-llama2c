// test_math.c - Comprehensive unit tests for xv6 math library
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "user/xv6_math.c"
#include "test_data.h"

// ------------------------------------
// Helper utilities
// ------------------------------------
void print_float(float value) {
    if (xv6_isnan(value)) { printf("NaN"); return; }
    if (xv6_isinf(value)) { printf(value > 0 ? "Inf" : "-Inf"); return; }
    if (value < 0) { printf("-"); value = -value; }
    int int_part = (int)value;
    printf("%d.", int_part);
    float frac = value - (float)int_part;
    for (int i = 0; i < 6; i++) {
        frac *= 10.0f;
        int digit = (int)frac;
        printf("%d", digit);
        frac -= (float)digit;
    }
}

int float_equals(float a, float b, float epsilon) {
    if (xv6_isnan(a) && xv6_isnan(b)) return 1;
    if (xv6_isnan(a) || xv6_isnan(b)) return 0;
    if (xv6_isinf(a) && xv6_isinf(b)) return (a > 0) == (b > 0);
    if (xv6_isinf(a) || xv6_isinf(b)) return 0;
    float diff = xv6_fabsf(a - b);
    return diff < epsilon;
}

// ------------------------------------
// Struct for passing test results back
// ------------------------------------
typedef struct {
    int total;
    int passed;
    int failed;
} TestResult;

// Helper macro to accumulate totals
#define ADD_RESULTS(dest, src) \
    do { \
        (dest).total += (src).total; \
        (dest).passed += (src).passed; \
        (dest).failed += (src).failed; \
    } while (0)

// ------------------------------------
// Each test returns a TestResult
// ------------------------------------
TestResult test_sqrtf_function() {
    TestResult res = { sqrtf_count, 0, 0 };
    printf("\n=== Testing sqrtf ===\n");
    for (int i = 0; i < sqrtf_count; i++) {
        float input = sqrtf_tests[i][0];
        float expected = sqrtf_tests[i][1];
        float result = xv6_sqrtf(input);
        int ok = float_equals(result, expected, 1e-5f);
        if (ok) res.passed++; else {
            res.failed++;
            if (res.failed <= 5) {
                printf("  FAIL: sqrtf("); print_float(input);
                printf(") = "); print_float(result);
                printf(", expected "); print_float(expected); printf("\n");
            }
        }
    }
    printf("Results: %d passed, %d failed\n", res.passed, res.failed);
    return res;
}

TestResult test_expf_function() {
    TestResult res = { expf_count, 0, 0 };
    printf("\n=== Testing expf ===\n");
    for (int i = 0; i < expf_count; i++) {
        float input = expf_tests[i][0];
        float expected = expf_tests[i][1];
        float result = xv6_expf(input);
        int ok = float_equals(result, expected, 1e-5f);
        if (ok) res.passed++; else {
            res.failed++;
            if (res.failed <= 5) {
                printf("  FAIL: expf("); print_float(input);
                printf(") = "); print_float(result);
                printf(", expected "); print_float(expected); printf("\n");
            }
        }
    }
    printf("Results: %d passed, %d failed\n", res.passed, res.failed);
    return res;
}

TestResult test_powf_function() {
    TestResult res = { powf_count, 0, 0 };
    printf("\n=== Testing powf ===\n");
    for (int i = 0; i < powf_count; i++) {
        float base = powf_tests[i][0];
        float exp = powf_tests[i][1];
        float expected = powf_tests[i][2];
        float result = xv6_powf(base, exp);
        int ok = float_equals(result, expected, 1e-5f);
        if (ok) res.passed++; else {
            res.failed++;
            if (res.failed <= 5) {
                printf("  FAIL: powf("); print_float(base);
                printf(", "); print_float(exp);
                printf(") = "); print_float(result);
                printf(", expected "); print_float(expected); printf("\n");
            }
        }
    }
    printf("Results: %d passed, %d failed\n", res.passed, res.failed);
    return res;
}

TestResult test_sinf_function() {
    TestResult res = { sinf_count, 0, 0 };
    printf("\n=== Testing sinf ===\n");
    for (int i = 0; i < sinf_count; i++) {
        float input = sinf_tests[i][0];
        float expected = sinf_tests[i][1];
        float result = xv6_sinf(input);
        int ok = float_equals(result, expected, 1e-5f);
        if (ok) res.passed++; else {
            res.failed++;
            if (res.failed <= 5) {
                printf("  FAIL: sinf("); print_float(input);
                printf(") = "); print_float(result);
                printf(", expected "); print_float(expected); printf("\n");
            }
        }
    }
    printf("Results: %d passed, %d failed\n", res.passed, res.failed);
    return res;
}

TestResult test_cosf_function() {
    TestResult res = { cosf_count, 0, 0 };
    printf("\n=== Testing cosf ===\n");
    for (int i = 0; i < cosf_count; i++) {
        float input = cosf_tests[i][0];
        float expected = cosf_tests[i][1];
        float result = xv6_cosf(input);
        int ok = float_equals(result, expected, 1e-5f);
        if (ok) res.passed++; else {
            res.failed++;
            if (res.failed <= 5) {
                printf("  FAIL: cosf("); print_float(input);
                printf(") = "); print_float(result);
                printf(", expected "); print_float(expected); printf("\n");
            }
        }
    }
    printf("Results: %d passed, %d failed\n", res.passed, res.failed);
    return res;
}

TestResult test_fabsf_function() {
    TestResult res = { fabsf_count, 0, 0 };
    printf("\n=== Testing fabsf ===\n");
    for (int i = 0; i < fabsf_count; i++) {
        float input = fabsf_tests[i][0];
        float expected = fabsf_tests[i][1];
        float result = xv6_fabsf(input);
        int ok = float_equals(result, expected, 1e-8f);
        if (ok) res.passed++; else {
            res.failed++;
            if (res.failed <= 5) {
                printf("  FAIL: fabsf("); print_float(input);
                printf(") = "); print_float(result);
                printf(", expected "); print_float(expected); printf("\n");
            }
        }
    }
    printf("Results: %d passed, %d failed\n", res.passed, res.failed);
    return res;
}

// ------------------------------------
// Unified summary runner
// ------------------------------------
TestResult run_all_math_tests(void) {
    TestResult total = {0, 0, 0};

    ADD_RESULTS(total, test_sqrtf_function());
    ADD_RESULTS(total, test_expf_function());
    ADD_RESULTS(total, test_powf_function());
    ADD_RESULTS(total, test_sinf_function());
    ADD_RESULTS(total, test_cosf_function());
    ADD_RESULTS(total, test_fabsf_function());

    printf("\n========================================\n");
    printf("MATH LIBRARY SUMMARY\n");
    printf("========================================\n");
    printf("Total Tests : %d\n", total.total);
    printf("Passed      : %d\n", total.passed);
    printf("Failed      : %d\n", total.failed);
    printf("========================================\n");

    return total;
}

// ------------------------------------
// Standalone entry point
// ------------------------------------
int main(int argc, char *argv[]) {
    printf("========================================\n");
    printf("xv6 Math Library Unit Tests\n");
    printf("========================================\n");

    TestResult result = run_all_math_tests();

    // Return values for test_milestone2 to capture
    if (argc > 1 && strcmp(argv[1], "summary") == 0) {
        printf("%d %d %d\n", result.total, result.passed, result.failed);
    }

    exit(0);
}

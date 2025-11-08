// test_math.c - Comprehensive unit tests for xv6 math library
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "user/xv6_math.c"

// Include the generated test data
// Run: python3 generate_math_tests.py > user/test_data.h
#include "test_data.h"

// Helper function to print floating point numbers
void print_float(float value) {
    if (xv6_isnan(value)) {
        printf("NaN");
        return;
    }
    if (xv6_isinf(value)) {
        if (value > 0)
            printf("Inf");
        else
            printf("-Inf");
        return;
    }
    
    if (value < 0) {
        printf("-");
        value = -value;
    }
    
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

// Check if two floats are approximately equal
int float_equals(float a, float b, float epsilon) {
    // Handle NaN cases
    if (xv6_isnan(a) && xv6_isnan(b))
        return 1;
    if (xv6_isnan(a) || xv6_isnan(b))
        return 0;
    
    // Handle infinity cases
    if (xv6_isinf(a) && xv6_isinf(b))
        return (a > 0) == (b > 0);  // Same sign infinity
    if (xv6_isinf(a) || xv6_isinf(b))
        return 0;
    
    // Normal comparison
    float diff = xv6_fabsf(a - b);
    return diff < epsilon;
}

// Test sqrtf function
void test_sqrtf_function() {
    printf("\n=== Testing sqrtf ===\n");
    printf("Running %d test cases...\n", sqrtf_count);
    
    int passed = 0;
    int failed = 0;
    float max_error = 0.0f;
    float sum_error = 0.0f;
    int error_count = 0;
    
    for (int i = 0; i < sqrtf_count; i++) {
        float input = sqrtf_tests[i][0];
        float expected = sqrtf_tests[i][1];
        float result = xv6_sqrtf(input);
        
        int is_correct = float_equals(result, expected, 1e-5f);
        
        if (is_correct) {
            passed++;
        } else {
            failed++;
            if (failed <= 5) {  // Print first 5 failures
                printf("  FAIL: sqrtf(");
                print_float(input);
                printf(") = ");
                print_float(result);
                printf(", expected ");
                print_float(expected);
                printf("\n");
            }
        }
        
        // Calculate error for non-special values
        if (!xv6_isnan(expected) && !xv6_isinf(expected) && 
            !xv6_isnan(result) && !xv6_isinf(result)) {
            float error = xv6_fabsf(result - expected);
            if (error > max_error)
                max_error = error;
            sum_error += error;
            error_count++;
        }
    }
    
    printf("Results: %d passed, %d failed\n", passed, failed);
    if (error_count > 0) {
        printf("Max error: ");
        print_float(max_error);
        printf("\nAvg error: ");
        print_float(sum_error / error_count);
        printf("\n");
    }
}

// Test expf function
void test_expf_function() {
    printf("\n=== Testing expf ===\n");
    printf("Running %d test cases...\n", expf_count);
    
    int passed = 0;
    int failed = 0;
    float max_error = 0.0f;
    float sum_error = 0.0f;
    int error_count = 0;
    
    for (int i = 0; i < expf_count; i++) {
        float input = expf_tests[i][0];
        float expected = expf_tests[i][1];
        float result = xv6_expf(input);
        
        int is_correct = float_equals(result, expected, 1e-5f);
        
        if (is_correct) {
            passed++;
        } else {
            failed++;
            if (failed <= 5) {
                printf("  FAIL: expf(");
                print_float(input);
                printf(") = ");
                print_float(result);
                printf(", expected ");
                print_float(expected);
                printf("\n");
            }
        }
        
        if (!xv6_isnan(expected) && !xv6_isinf(expected) && 
            !xv6_isnan(result) && !xv6_isinf(result)) {
            float error = xv6_fabsf(result - expected);
            if (error > max_error)
                max_error = error;
            sum_error += error;
            error_count++;
        }
    }
    
    printf("Results: %d passed, %d failed\n", passed, failed);
    if (error_count > 0) {
        printf("Max error: ");
        print_float(max_error);
        printf("\nAvg error: ");
        print_float(sum_error / error_count);
        printf("\n");
    }
}

// Test powf function
void test_powf_function() {
    printf("\n=== Testing powf ===\n");
    printf("Running %d test cases...\n", powf_count);
    
    int passed = 0;
    int failed = 0;
    float max_error = 0.0f;
    float sum_error = 0.0f;
    int error_count = 0;
    
    for (int i = 0; i < powf_count; i++) {
        float base = powf_tests[i][0];
        float exp = powf_tests[i][1];
        float expected = powf_tests[i][2];
        float result = xv6_powf(base, exp);
        
        int is_correct = float_equals(result, expected, 1e-5f);
        
        if (is_correct) {
            passed++;
        } else {
            failed++;
            if (failed <= 5) {
                printf("  FAIL: powf(");
                print_float(base);
                printf(", ");
                print_float(exp);
                printf(") = ");
                print_float(result);
                printf(", expected ");
                print_float(expected);
                printf("\n");
            }
        }
        
        if (!xv6_isnan(expected) && !xv6_isinf(expected) && 
            !xv6_isnan(result) && !xv6_isinf(result)) {
            float error = xv6_fabsf(result - expected);
            if (error > max_error)
                max_error = error;
            sum_error += error;
            error_count++;
        }
    }
    
    printf("Results: %d passed, %d failed\n", passed, failed);
    if (error_count > 0) {
        printf("Max error: ");
        print_float(max_error);
        printf("\nAvg error: ");
        print_float(sum_error / error_count);
        printf("\n");
    }
}

// Test sinf function
void test_sinf_function() {
    printf("\n=== Testing sinf ===\n");
    printf("Running %d test cases...\n", sinf_count);
    
    int passed = 0;
    int failed = 0;
    float max_error = 0.0f;
    float sum_error = 0.0f;
    int error_count = 0;
    
    for (int i = 0; i < sinf_count; i++) {
        float input = sinf_tests[i][0];
        float expected = sinf_tests[i][1];
        float result = xv6_sinf(input);
        
        int is_correct = float_equals(result, expected, 1e-5f);
        
        if (is_correct) {
            passed++;
        } else {
            failed++;
            if (failed <= 5) {
                printf("  FAIL: sinf(");
                print_float(input);
                printf(") = ");
                print_float(result);
                printf(", expected ");
                print_float(expected);
                printf("\n");
            }
        }
        
        if (!xv6_isnan(expected) && !xv6_isinf(expected) && 
            !xv6_isnan(result) && !xv6_isinf(result)) {
            float error = xv6_fabsf(result - expected);
            if (error > max_error)
                max_error = error;
            sum_error += error;
            error_count++;
        }
    }
    
    printf("Results: %d passed, %d failed\n", passed, failed);
    if (error_count > 0) {
        printf("Max error: ");
        print_float(max_error);
        printf("\nAvg error: ");
        print_float(sum_error / error_count);
        printf("\n");
    }
}

// Test cosf function
void test_cosf_function() {
    printf("\n=== Testing cosf ===\n");
    printf("Running %d test cases...\n", cosf_count);
    
    int passed = 0;
    int failed = 0;
    float max_error = 0.0f;
    float sum_error = 0.0f;
    int error_count = 0;
    
    for (int i = 0; i < cosf_count; i++) {
        float input = cosf_tests[i][0];
        float expected = cosf_tests[i][1];
        float result = xv6_cosf(input);
        
        int is_correct = float_equals(result, expected, 1e-5f);
        
        if (is_correct) {
            passed++;
        } else {
            failed++;
            if (failed <= 5) {
                printf("  FAIL: cosf(");
                print_float(input);
                printf(") = ");
                print_float(result);
                printf(", expected ");
                print_float(expected);
                printf("\n");
            }
        }
        
        if (!xv6_isnan(expected) && !xv6_isinf(expected) && 
            !xv6_isnan(result) && !xv6_isinf(result)) {
            float error = xv6_fabsf(result - expected);
            if (error > max_error)
                max_error = error;
            sum_error += error;
            error_count++;
        }
    }
    
    printf("Results: %d passed, %d failed\n", passed, failed);
    if (error_count > 0) {
        printf("Max error: ");
        print_float(max_error);
        printf("\nAvg error: ");
        print_float(sum_error / error_count);
        printf("\n");
    }
}

// Test fabsf function
void test_fabsf_function() {
    printf("\n=== Testing fabsf ===\n");
    printf("Running %d test cases...\n", fabsf_count);
    
    int passed = 0;
    int failed = 0;
    float max_error = 0.0f;
    float sum_error = 0.0f;
    
    for (int i = 0; i < fabsf_count; i++) {
        float input = fabsf_tests[i][0];
        float expected = fabsf_tests[i][1];
        float result = xv6_fabsf(input);
        
        int is_correct = float_equals(result, expected, 1e-8f);
        
        if (is_correct) {
            passed++;
        } else {
            failed++;
            if (failed <= 5) {
                printf("  FAIL: fabsf(");
                print_float(input);
                printf(") = ");
                print_float(result);
                printf(", expected ");
                print_float(expected);
                printf("\n");
            }
        }
        
        float error = xv6_fabsf(result - expected);
        if (error > max_error)
            max_error = error;
        sum_error += error;
    }
    
    printf("Results: %d passed, %d failed\n", passed, failed);
    printf("Max error: ");
    print_float(max_error);
    printf("\nAvg error: ");
    print_float(sum_error / fabsf_count);
    printf("\n");
}

// Summary statistics
void print_summary() {
    int total_tests = sqrtf_count + expf_count + powf_count + 
                      sinf_count + cosf_count + fabsf_count;
    
    printf("\n========================================\n");
    printf("SUMMARY\n");
    printf("========================================\n");
    printf("Total test cases: %d\n", total_tests);
    printf("  sqrtf: %d\n", sqrtf_count);
    printf("  expf:  %d\n", expf_count);
    printf("  powf:  %d\n", powf_count);
    printf("  sinf:  %d\n", sinf_count);
    printf("  cosf:  %d\n", cosf_count);
    printf("  fabsf: %d\n", fabsf_count);
    printf("========================================\n");
}

int main(int argc, char *argv[]) {
    printf("========================================\n");
    printf("xv6 Math Library Unit Tests\n");
    printf("========================================\n");
    printf("Target accuracy: 1e-5 (0.00001)\n");
    
    print_summary();
    
    // Run all tests
    test_sqrtf_function();
    test_expf_function();
    test_powf_function();
    test_sinf_function();
    test_cosf_function();
    test_fabsf_function();
    
    printf("\n========================================\n");
    printf("All tests completed!\n");
    printf("========================================\n");
    
    exit(0);
}
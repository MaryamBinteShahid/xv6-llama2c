#include "xv6_stdlib.h"
#include "user.h"


// Comparison function for integers
int compare_ints(const void *a, const void *b) {
    int ia = *(int*)a;
    int ib = *(int*)b;
    if (ia < ib) return -1;
    if (ia > ib) return 1;
    return 0;
}

// Comparison function for floats (can't use subtraction)
int compare_floats(const void *a, const void *b) {
    float fa = *(float*)a;
    float fb = *(float*)b;
    if (fa < fb) return -1;
    if (fa > fb) return 1;
    return 0;
}



// Helper function to check if two doubles are approximately equal
int double_equals(double a, double b) {
    double diff = a - b;
    if (diff < 0) diff = -diff;
    return diff < 0.0001;  // Tolerance for floating point comparison
}


int test_stdlib_atoi(void) {
    printf("\nTesting stdlib_atoi...\n");
    // Test 1: Positive number
    printf("Test 1: Positive number (\"42\")\n");
    int result1 = stdlib_atoi("42");
    if (result1 == 42)
        printf("  PASSED: Result = 42\n");
    else
        printf("  FAILED: Expected 42\n");
    
    // Test 2: Negative number
    printf("Test 2: Negative number (\"-123\")\n");
    int result2 = stdlib_atoi("-123");
    if (result2 == -123)
        printf("  PASSED: Result = -123\n");
    else
        printf("  FAILED: Expected -123\n");
    
    // Test 3: Leading whitespace
    printf("Test 3: Leading whitespace (\"  456\")\n");
    int result3 = stdlib_atoi("  456");
    if (result3 == 456)
        printf("  PASSED: Result = 456\n");
    else
        printf("  FAILED: Expected 456\n");
    
    // Test 4: Invalid input (non-numeric)
    printf("Test 4: Invalid input (\"abc\")\n");
    int result4 = stdlib_atoi("abc");
    if (result4 == 0)
        printf("  PASSED: Result = 0 (no digits found)\n");
    else
        printf("  FAILED: Expected 0\n");
    
    // Test 5: Overflow (large number)
	printf("Test 6.1: Overflow test (\"2147483647\")\n");
    int result6 = stdlib_atoi("2147483647");
    if (result6 == 2147483647)
        printf("  PASSED: Result = 2147483647 (INT_MAX)\n");
    else
        printf("  FAILED: Overflow occurred\n");
    printf("Test 6.2: Overflow test (\"2147483648\")\n");
     result6 = stdlib_atoi("2147483648");
    if (result6 == 2147483648)
        printf("  PASSED: Result = 2147483648 (INT_MAX)\n");
    else
        printf("  Overflow occurred\n");
    
    // Test 7: Positive sign
    printf("Test 7: Positive sign (\"+789\")\n");
    int result7 = stdlib_atoi("+789");
    if (result7 == 789)
        printf("  PASSED: Result = 789\n");
    else
        printf("  FAILED: Expected 789\n");
    
    // Test 8: Zero
    printf("Test 8: Zero (\"0\")\n");
    int result8 = stdlib_atoi("0");
    if (result8 == 0)
        printf("  PASSED: Result = 0\n");
    else
        printf("  FAILED: Expected 0\n");
    
    return 0;
}

int test_atof(void) {
    printf("\nTesting atof...\n");
    // Test 1: Integer as float
    printf("Test 1: Integer as float (\"42\")\n");
    double result1 = atof("42");
    if (double_equals(result1, 42.0))
        printf("  PASSED: Result = 42.0\n");
    else
        printf("  FAILED: Expected 42.0\n");
    
    // Test 2: Fractional number
    printf("Test 2: Fractional number (\"3.14159\")\n");
    double result2 = atof("3.14159");
    if (double_equals(result2, 3.14159))
        printf("  PASSED: Result = 3.14159\n");
    else
        printf("  FAILED: Expected 3.14159\n");
    
    // Test 3: Scientific notation (1.5e-3)
    printf("Test 3: Scientific notation (\"1.5e-3\")\n");
    double result3 = atof("1.5e-3");
    if (double_equals(result3, 0.0015))
        printf("  PASSED: Result = 0.0015\n");
    else
        printf("  FAILED: Expected 0.0015\n");
    
    // Test 4: Negative number
    printf("Test 4: Negative number (\"-123.45\")\n");
    double result4 = atof("-123.45");
    if (double_equals(result4, -123.45))
        printf("  PASSED: Result = -123.45\n");
    else
        printf("  FAILED: Expected -123.45\n");
    
    // Test 5: Leading whitespace
    printf("Test 5: Leading whitespace (\"  42.5\")\n");
    double result5 = atof("  42.5");
    if (double_equals(result5, 42.5))
        printf("  PASSED: Result = 42.5\n");
    else
        printf("  FAILED: Expected 42.5\n");

    return 0;
}

int test_qsort(void) {
    printf("\nTesting qsort...\n");
    // Test 1: Sort unsorted integers
    printf("Test 1: Sort unsorted integers\n");
    int arr1[] = {5, 2, 8, 1, 9, 3};
    int expected1[] = {1, 2, 3, 5, 8, 9};
    qsort(arr1, 6, sizeof(int), compare_ints);
    
    int pass1 = 1;
    for (int i = 0; i < 6; i++) {
        if (arr1[i] != expected1[i]) {
            pass1 = 0;
            break;
        }
    }
    if (pass1)
        printf("  PASSED: Array sorted correctly\n");
    else
        printf("  FAILED: Array not sorted correctly\n");
    
    // Test 2: Sort floats with custom comparator
    printf("Test 2: Sort floats with custom comparator\n");
    float arr2[] = {3.14, 1.41, 2.71, 0.57, 1.73};
    qsort(arr2, 5, sizeof(float), compare_floats);
    
    int pass2 = 1;
    for (int i = 0; i < 4; i++) {
        if (arr2[i] > arr2[i+1]) {
            pass2 = 0;
            break;
        }
    }
    if (pass2)
        printf("  PASSED: Floats sorted correctly\n");
    else
        printf("  FAILED: Floats not sorted correctly\n");
    
    // Test 3: Already sorted array
    printf("Test 3: Already sorted array\n");
    int arr3[] = {1, 2, 3, 4, 5};
    int expected3[] = {1, 2, 3, 4, 5};
    qsort(arr3, 5, sizeof(int), compare_ints);
    
    int pass3 = 1;
    for (int i = 0; i < 5; i++) {
        if (arr3[i] != expected3[i]) {
            pass3 = 0;
            break;
        }
    }
    if (pass3)
        printf("  PASSED: Already sorted array unchanged\n");
    else
        printf("  FAILED: Already sorted array modified incorrectly\n");
    
    // Test 4: Reverse sorted array
    printf("Test 4: Reverse sorted array\n");
    int arr4[] = {9, 7, 5, 3, 1};
    int expected4[] = {1, 3, 5, 7, 9};
    qsort(arr4, 5, sizeof(int), compare_ints);
    
    int pass4 = 1;
    for (int i = 0; i < 5; i++) {
        if (arr4[i] != expected4[i]) {
            pass4 = 0;
            break;
        }
    }
    if (pass4)
        printf("  PASSED: Reverse sorted array sorted correctly\n");
    else
        printf("  FAILED: Reverse sorted array not sorted correctly\n");
    
    // Test 5: Single element array
    printf("Test 5: Single element array\n");
    int arr5[] = {42};
    qsort(arr5, 1, sizeof(int), compare_ints);
    
    if (arr5[0] == 42)
        printf("  PASSED: Single element unchanged\n");
    else
        printf("  FAILED: Single element modified\n");
    
    // Test 6: Array with duplicates
    printf("Test 6: Array with duplicates\n");
    int arr6[] = {5, 2, 8, 2, 5, 1};
    qsort(arr6, 6, sizeof(int), compare_ints);
    
    int pass6 = 1;
    for (int i = 0; i < 5; i++) {
        if (arr6[i] > arr6[i+1]) {
            pass6 = 0;
            break;
        }
    }
    if (pass6)
        printf("  PASSED: Array with duplicates sorted correctly\n");
    else
        printf("  FAILED: Array with duplicates not sorted correctly\n");
    
    return 0;
}


int test_bsearch(void) {
	printf("\nTesting bsearch....\n");
    // Test 1: Search for existing element
    printf("Test 1: Search for existing element (10)\n");
    int arr[] = {1, 3, 5, 7, 9, 11, 13, 15, 17, 19};
    int key1 = 7;
    int *result1 = (int*)bsearch(&key1, arr, 10, sizeof(int), compare_ints);
    
    if (result1 && *result1 == 7)
        printf(" Passed: Found 7\n");
    else
        printf("Test 1 failed: Could not find 7\n");
    
    // Test 2: Search for non-existing element
    printf("Test 2: Search for non-existent element (8)\n");
    int key2 = 8;
    int *result2 = (int*)bsearch(&key2, arr, 10, sizeof(int), compare_ints);
    
    if (result2 == NULL)
        printf(" Passed: Correctly returned NULL for 8\n");
    else
        printf("Test 2 failed: Should not have found 8\n");
    
    // Test 3: Search in single-element array
    printf("Test 3: Search in single-element array\n");
    int single[] = {42};
    int key3 = 42;
    int *result3 = (int*)bsearch(&key3, single, 1, sizeof(int), compare_ints);
    if (result3 && *result3 == 42)
        printf("  PASSED: Found element in single-element array\n");
    else
        printf("  FAILED: Could not find element in single-element array\n");
    
    // Test 4: Search in empty array
    printf("Test 4: Search in empty array\n");
    int key4 = 10;
    int *result4 = (int*)bsearch(&key4, arr, 0, sizeof(int), compare_ints);
    if (result4 == NULL)
        printf("  PASSED: Correctly returned NULL for empty array\n");
    else
        printf("  FAILED: Should return NULL for empty array\n");
    
    return 0;
}

int test_calloc() {
	printf("\nTesting calloc...\n");
     // Test 1: Allocate array of integers and verify all zeros
    printf("Test 1: Allocate array of 10 integers and verify all zeroes\n");
    int *arr = (int*)calloc(10, sizeof(int));
    if (arr == NULL) {
        printf("  FAILED: calloc returned NULL\n");
    } else {
        // Verify all elements are zero
        int all_zero = 1;
        for (int i = 0; i < 10; i++) {
            if (arr[i] != 0) {
                all_zero = 0;
                break;
            }
        }
        
        if (all_zero)
            printf("  PASSED: All elements are zero\n");
        else
            printf("  FAILED: Some elements are not zero\n");
        
        free(arr);
    }
    
    // Test 2: Allocate array of chars and verify all zeros
    printf("Test 2: Allocate array of 100 chars and verify all zeroes\n");
    char *carr = (char*)calloc(100, sizeof(char));
    if (carr == NULL) {
        printf("  FAILED: calloc returned NULL\n");
    } else {
        int all_zero = 1;
        for (int i = 0; i < 100; i++) {
            if (carr[i] != 0) {
                all_zero = 0;
                break;
            }
        }
        
        if (all_zero)
            printf("  PASSED: All bytes are zero\n");
        else
            printf("  FAILED: Some bytes are not zero\n");
        
        free(carr);
    }
    
    // Test 3: Check return value for size=0
    printf("Test 3: Allocate with size=0\n");
    void *ptr = calloc(0, sizeof(int));
    if (ptr == NULL) {
        printf("  PASSED: calloc(0, size) returned NULL\n");
    } else {
        printf("  PASSED: calloc(0, size) returned valid pointer\n");
        free(ptr);
    }
    
    // Test 4: Check return value for nmemb=0
    printf("Test 4: Allocate with nmemb=0\n");
    ptr = calloc(10, 0);
    if (ptr == NULL) {
        printf("  PASSED: calloc(nmemb, 0) returned NULL\n");
    } else {
        printf("  PASSED: calloc(nmemb, 0) returned valid pointer\n");
        free(ptr);
    }
	return 0;
}

int main(){
	test_calloc();
	test_bsearch();
	test_qsort();
	test_atof();
	test_stdlib_atoi();
	return 0;
}

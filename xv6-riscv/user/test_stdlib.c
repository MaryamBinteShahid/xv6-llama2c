#include "xv6_stdlib.h"
#include "user.h"

// ------------------------------------
// Test result struct
// ------------------------------------
typedef struct {
    int total;
    int passed;
    int failed;
} TestResult;

#define TEST_MESSAGE(condition, message, res) \
    do { \
        (res).total++; \
        if (condition) { \
            (res).passed++; \
            printf("PASS: %s\n", message); \
        } else { \
            (res).failed++; \
            printf("FAIL: %s\n", message); \
        } \
    } while(0)

// ------------------------------------
// Helper functions
// ------------------------------------
int compare_ints(const void *a, const void *b) {
    int ia = *(int*)a;
    int ib = *(int*)b;
    return (ia > ib) - (ia < ib);
}

int compare_floats(const void *a, const void *b) {
    float fa = *(float*)a;
    float fb = *(float*)b;
    return (fa > fb) - (fa < fb);
}

int double_equals(double a, double b) {
    double diff = a - b;
    if (diff < 0) diff = -diff;
    return diff < 0.0001;
}

// ------------------------------------
// Individual tests
// ------------------------------------
TestResult test_stdlib_atoi_func(void) {
    TestResult res = {0,0,0};
    TEST_MESSAGE(stdlib_atoi("42") == 42, "atoi positive", res);
    TEST_MESSAGE(stdlib_atoi("-123") == -123, "atoi negative", res);
    TEST_MESSAGE(stdlib_atoi("  456") == 456, "atoi leading whitespace", res);
    TEST_MESSAGE(stdlib_atoi("abc") == 0, "atoi invalid input", res);
    TEST_MESSAGE(stdlib_atoi("2147483647") == 2147483647, "atoi INT_MAX", res);
    TEST_MESSAGE(stdlib_atoi("+789") == 789, "atoi positive sign", res);
    TEST_MESSAGE(stdlib_atoi("0") == 0, "atoi zero", res);
    return res;
}

TestResult test_atof_func(void) {
    TestResult res = {0,0,0};
    TEST_MESSAGE(double_equals(atof("42"), 42.0), "atof integer", res);
    TEST_MESSAGE(double_equals(atof("3.14159"), 3.14159), "atof fraction", res);
    TEST_MESSAGE(double_equals(atof("1.5e-3"), 0.0015), "atof scientific", res);
    TEST_MESSAGE(double_equals(atof("-123.45"), -123.45), "atof negative", res);
    TEST_MESSAGE(double_equals(atof("  42.5"), 42.5), "atof leading whitespace", res);
    return res;
}

TestResult test_qsort_func(void) {
    TestResult res = {0,0,0};
    int arr1[] = {5,2,8,1,9,3};
    int expected1[] = {1,2,3,5,8,9};
    qsort(arr1, 6, sizeof(int), compare_ints);
    int ok1 = 1;
    for (int i=0;i<6;i++) if(arr1[i]!=expected1[i]) ok1=0;
    TEST_MESSAGE(ok1, "qsort integers", res);

    float arr2[] = {3.14,1.41,2.71,0.57,1.73};
    qsort(arr2,5,sizeof(float),compare_floats);
    int ok2 = 1;
    for(int i=0;i<4;i++) if(arr2[i]>arr2[i+1]) ok2=0;
    TEST_MESSAGE(ok2, "qsort floats", res);

    int arr3[] = {1,2,3,4,5};
    qsort(arr3,5,sizeof(int),compare_ints);
    int ok3 = 1;
    for(int i=0;i<5;i++) if(arr3[i] != i+1) ok3=0;
    TEST_MESSAGE(ok3, "qsort already sorted", res);

    int arr4[] = {9,7,5,3,1};
    int expected4[] = {1,3,5,7,9};
    qsort(arr4,5,sizeof(int),compare_ints);
    int ok4=1;
    for(int i=0;i<5;i++) if(arr4[i]!=expected4[i]) ok4=0;
    TEST_MESSAGE(ok4, "qsort reverse sorted", res);

    int arr5[] = {42};
    qsort(arr5,1,sizeof(int),compare_ints);
    TEST_MESSAGE(arr5[0]==42, "qsort single element", res);

    int arr6[] = {5,2,8,2,5,1};
    qsort(arr6,6,sizeof(int),compare_ints);
    int ok6=1;
    for(int i=0;i<5;i++) if(arr6[i]>arr6[i+1]) ok6=0;
    TEST_MESSAGE(ok6, "qsort duplicates", res);

    return res;
}

TestResult test_bsearch_func(void) {
    TestResult res={0,0,0};
    int arr[] = {1,3,5,7,9,11,13,15,17,19};
    int key1=7;
    int *r1=(int*)bsearch(&key1,arr,10,sizeof(int),compare_ints);
    TEST_MESSAGE(r1 && *r1==7, "bsearch existing element", res);

    int key2=8;
    int *r2=(int*)bsearch(&key2,arr,10,sizeof(int),compare_ints);
    TEST_MESSAGE(r2==NULL, "bsearch non-existing element", res);

    int single[] = {42};
    int key3 = 42;
    int *r3 = (int*)bsearch(&key3,single,1,sizeof(int),compare_ints);
    TEST_MESSAGE(r3 && *r3==42, "bsearch single element", res);

    int *r4 = (int*)bsearch(&key1,arr,0,sizeof(int),compare_ints);
    TEST_MESSAGE(r4==NULL, "bsearch empty array", res);

    return res;
}

TestResult test_calloc_func(void) {
    TestResult res={0,0,0};
    int *arr = (int*)calloc(10,sizeof(int));
    int ok1=1;
    if(arr) {
        for(int i=0;i<10;i++) if(arr[i]!=0) ok1=0;
        free(arr);
    } else ok1=0;
    TEST_MESSAGE(ok1,"calloc int array", res);

    char *carr = (char*)calloc(100,sizeof(char));
    int ok2=1;
    if(carr) {
        for(int i=0;i<100;i++) if(carr[i]!=0) ok2=0;
        free(carr);
    } else ok2=0;
    TEST_MESSAGE(ok2,"calloc char array", res);

    void *p1 = calloc(0,sizeof(int));
    TEST_MESSAGE(p1==NULL,"calloc size=0", res);

    void *p2 = calloc(10,0);
    TEST_MESSAGE(p2==NULL,"calloc nmemb=0", res);

    return res;
}

// ------------------------------------
// Aggregate runner
// ------------------------------------
TestResult run_all_stdlib_tests(void) {
    TestResult total={0,0,0};
    TestResult r;

    r = test_stdlib_atoi_func();    total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r = test_atof_func();           total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r = test_qsort_func();          total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r = test_bsearch_func();        total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r = test_calloc_func();         total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;

    printf("\n=== STDLIB TEST SUMMARY ===\n");
    printf("Total: %d, Passed: %d, Failed: %d\n", total.total, total.passed, total.failed);

    return total;
}

// ------------------------------------
// Main entry (standalone support)
// ------------------------------------
int main(int argc, char *argv[]) {
    TestResult result = run_all_stdlib_tests();

    if(argc>1 && strcmp(argv[1],"summary")==0) {
        printf("%d %d %d\n", result.total, result.passed, result.failed);
    }

    exit(0);
}

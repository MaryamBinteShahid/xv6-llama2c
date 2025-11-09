#include "kernel/types.h"
#include "kernel/stat.h"
#include "user.h"
#include "stringlib.h"

// Test result tracking
int total_tests = 0;
int passed_tests = 0;

#define TEST_MESSAGE(condition, message) \
    do { \
        total_tests++; \
        if (condition) { \
            passed_tests++; \
            printf("PASS: %s\n", message); \
        } else { \
            printf("FAIL: %s\n", message); \
        } \
    } while(0)

// Helper function to compare buffers
int buffer_equals(const char* buf1, const char* buf2, int length) {
    for (int i = 0; i < length; i++) {
        if (buf1[i] != buf2[i]) return 0;
    }
    return 1;
}

void test_memcpy_cases() {
    printf("\n=== Testing memcpy ===\n");
    
    // Normal copy
    char src1[] = "Hello, World!";
    char dest1[20];
    memcpy(dest1, src1, strlen(src1) + 1);
    TEST_MESSAGE(strcmp(dest1, "Hello, World!") == 0, "Normal copy");
    printf("  Expected: 'Hello, World!', Got: '%s'\n", dest1);
    
    // Verify null termination
    TEST_MESSAGE(dest1[strlen(src1)] == '\0', "Null termination after normal copy");
    
    // Overlapping regions (undefined behavior test)
    char overlap_buf[20] = "abcdefghij";
    memcpy(overlap_buf + 2, overlap_buf, 5);
    TEST_MESSAGE(1, "Overlapping regions - no crash");
    printf("  After overlap: '%.*s'\n", 10, overlap_buf);
    
    // Zero length
    char dest3[10] = "Original";
    char src3[] = "NewData";
    memcpy(dest3, src3, 0);
    TEST_MESSAGE(strcmp(dest3, "Original") == 0, "Zero length copy");
}

void test_memset_cases() {
    printf("\n=== Testing memset ===\n");
    
    // Normal set
    char buffer1[10];
    memset(buffer1, 'A', 5);
    buffer1[5] = '\0';
    TEST_MESSAGE(strcmp(buffer1, "AAAAA") == 0, "Normal set");
    printf("  Set to 'A': '%s'\n", buffer1);
    
    // Set to 0
    char buffer2[10] = "Hello";
    memset(buffer2, 0, 5);
    int zero_test = 1;
    for (int i = 0; i < 5; i++) {
        if (buffer2[i] != 0) zero_test = 0;
    }
    TEST_MESSAGE(zero_test, "Set to zero");
    
    // Set entire buffer
    char buffer3[10];
    memset(buffer3, 'X', sizeof(buffer3));
    int full_test = 1;
    for (int i = 0; i < sizeof(buffer3); i++) {
        if (buffer3[i] != 'X') full_test = 0;
    }
    TEST_MESSAGE(full_test, "Set entire buffer");
    
    // Zero length set
    char buffer4[10] = "Test";
    memset(buffer4, 'X', 0);
    TEST_MESSAGE(strcmp(buffer4, "Test") == 0, "Zero length set");
}

void test_strcmp_cases() {
    printf("\n=== Testing strcmp ===\n");
    
    TEST_MESSAGE(strcmp("hello", "hello") == 0, "Equal strings");
    printf("  'hello' vs 'hello' = %d\n", strcmp("hello", "hello"));
    
    TEST_MESSAGE(strcmp("apple", "banana") < 0, "First string less");
    printf("  'apple' vs 'banana' = %d\n", strcmp("apple", "banana"));
    
    TEST_MESSAGE(strcmp("zebra", "apple") > 0, "First string greater");
    printf("  'zebra' vs 'apple' = %d\n", strcmp("zebra", "apple"));
    
    TEST_MESSAGE(strcmp("", "") == 0, "Empty strings");
    printf("  '' vs '' = %d\n", strcmp("", ""));
}

void test_strlen_cases() {
    printf("\n=== Testing strlen ===\n");
    
    TEST_MESSAGE(strlen("hello") == 5, "Normal string");
    printf("  'hello' length = %d\n", strlen("hello"));
    
    TEST_MESSAGE(strlen("") == 0, "Empty string");
    printf("  '' length = %d\n", strlen(""));
    
    char long_str[] = "This is a longer test string";
    int len = strlen(long_str);
    TEST_MESSAGE(len == 28, "Long string");
    printf("  Long string length = %d\n", len);
}

void test_strcpy_cases() {
    printf("\n=== Testing strcpy ===\n");
    char dest[20];
    
    strcpy(dest, "test");
    TEST_MESSAGE(strcmp(dest, "test") == 0, "Normal copy");
    printf("  Normal: Expected 'test', Got '%s'\n", dest);
    
    strcpy(dest, "");
    TEST_MESSAGE(strcmp(dest, "") == 0, "Empty string copy");
    printf("  Empty: Expected '', Got '%s'\n", dest);
    
    // Verify null termination
    TEST_MESSAGE(dest[0] == '\0', "strcpy null termination for empty string");
}

void test_sprintf0_cases() {
    printf("\n=== Testing sprintf0 ===\n");
    char buffer[100];
    
    // Empty format string
    int len = sprintf0(buffer, "");
    TEST_MESSAGE(strcmp(buffer, "") == 0, "Empty format string");
    TEST_MESSAGE(len == 0, "Empty format string returns length 0");
    printf("  Empty: '%s' (len=%d)\n", buffer, len);
    
    // Simple string
    len = sprintf0(buffer, "Hello World");
    TEST_MESSAGE(strcmp(buffer, "Hello World") == 0, "Simple string");
    TEST_MESSAGE(len == 11, "Simple string correct length");
    printf("  Simple: '%s' (len=%d)\n", buffer, len);
    
    // String with % signs (should not be interpreted)
    len = sprintf0(buffer, "100% complete %d %s");
    TEST_MESSAGE(strcmp(buffer, "100% complete %d %s") == 0, "Literal % signs");
    printf("  Literal %%: '%s' (len=%d)\n", buffer, len);
}

void test_sprintf1_cases() {
    printf("\n=== Testing sprintf1 ===\n");
    char buffer[100];
    
    // Integer formatting
    int len = sprintf1(buffer, "Number: %d", (void*)42);
    TEST_MESSAGE(strcmp(buffer, "Number: 42") == 0, "Integer formatting");
    TEST_MESSAGE(len == 10, "Integer formatting correct length");
    printf("  Integer: Expected 'Number: 42', Got '%s' (len=%d)\n", buffer, len);
    
    // String formatting
    len = sprintf1(buffer, "Hello %s", (void*)"world");
    TEST_MESSAGE(strcmp(buffer, "Hello world") == 0, "String formatting");
    printf("  String: Expected 'Hello world', Got '%s' (len=%d)\n", buffer, len);
    
    // Char formatting
    len = sprintf1(buffer, "Char: %c", (void*)'A');
    TEST_MESSAGE(strcmp(buffer, "Char: A") == 0, "Char formatting");
    printf("  Char: Expected 'Char: A', Got '%s' (len=%d)\n", buffer, len);
    
    // Float formatting
    float fval = 3.14159;
    len = sprintf1(buffer, "Pi: %f", *(void**)&fval);
    printf("  Float: '%s' (len=%d)\n", buffer, len);
    TEST_MESSAGE(len > 0, "Float formatting - no crash");
    
    // Percent escape
    len = sprintf1(buffer, "100%% complete", (void*)0);
    TEST_MESSAGE(strcmp(buffer, "100% complete") == 0, "%% escape");
    printf("  %% escape: Expected '100%% complete', Got '%s' (len=%d)\n", buffer, len);
    
    // Unknown format specifier
    len = sprintf1(buffer, "Test %x", (void*)255);
    TEST_MESSAGE(strcmp(buffer, "Test %x") == 0, "Unknown format specifier");
    printf("  Unknown format: '%s' (len=%d)\n", buffer, len);
}

void test_sprintf2_cases() {
    printf("\n=== Testing sprintf2 ===\n");
    char buffer[100];
    
    // Mixed integer and string
    int len = sprintf2(buffer, "%s: %d points", (void*)"Player1", (void*)100);
    TEST_MESSAGE(strcmp(buffer, "Player1: 100 points") == 0, "Mixed string and integer");
    printf("  Mixed str/int: '%s' (len=%d)\n", buffer, len);
    
    // Float with precision
    float score = 95.5;
    len = sprintf2(buffer, "Score: %.2f", *(void**)&score, (void*)0);
    printf("  Float precision: '%s' (len=%d)\n", buffer, len);
    TEST_MESSAGE(len > 0, "Float with precision - no crash");
    
    // String and char
    len = sprintf2(buffer, "%s: grade %c", (void*)"Alice", (void*)'A');
    TEST_MESSAGE(strcmp(buffer, "Alice: grade A") == 0, "String and char");
    printf("  Str/char: '%s' (len=%d)\n", buffer, len);
}

void test_sprintf3_cases() {
    printf("\n=== Testing sprintf3 ===\n");
    char buffer[100];
    
    // Mixed formatting with precision
    float percentage = 95.5;
    int len = sprintf3(buffer, "%s scored %d (%.2f%%)", 
                      (void*)"Alice", (void*)95, *(void**)&percentage);
    printf("  Mixed with precision: '%s' (len=%d)\n", buffer, len);
    TEST_MESSAGE(len > 0, "Mixed formatting with precision - no crash");
    
    // Multiple floats with different precision
    float pi = 3.14159;
    float e = 2.71828;
    len = sprintf3(buffer, "Pi: %.4f, E: %.3f", 
                  *(void**)&pi, *(void**)&e, (void*)0);
    printf("  Multiple floats: '%s' (len=%d)\n", buffer, len);
    TEST_MESSAGE(len > 0, "Multiple floats - no crash");
}

void test_character_functions() {
    printf("\n=== Testing Character Functions ===\n");
    
    // isprint tests
    TEST_MESSAGE(isprint('A') == 1, "isprint('A')");
    TEST_MESSAGE(isprint('z') == 1, "isprint('z')");
    TEST_MESSAGE(isprint(' ') == 1, "isprint(' ')");
    TEST_MESSAGE(isprint('9') == 1, "isprint('9')");
    TEST_MESSAGE(isprint('!') == 1, "isprint('!')");
    TEST_MESSAGE(isprint('\0') == 0, "isprint('\\0')");
    TEST_MESSAGE(isprint('\n') == 0, "isprint('\\n')");
    TEST_MESSAGE(isprint('\t') == 0, "isprint('\\t')");
    
    // isspace tests
    TEST_MESSAGE(isspace(' ') == 1, "isspace(' ')");
    TEST_MESSAGE(isspace('\t') == 1, "isspace('\\t')");
    TEST_MESSAGE(isspace('\n') == 1, "isspace('\\n')");
    TEST_MESSAGE(isspace('\r') == 1, "isspace('\\r')");
    TEST_MESSAGE(isspace('\f') == 1, "isspace('\\f')");
    TEST_MESSAGE(isspace('\v') == 1, "isspace('\\v')");
    TEST_MESSAGE(isspace('A') == 0, "isspace('A')");
    TEST_MESSAGE(isspace('9') == 0, "isspace('9')");
    TEST_MESSAGE(isspace('!') == 0, "isspace('!')");
}

void test_buffer_safety() {
    printf("\n=== Testing Buffer Safety ===\n");
    
    // Test sprintf with small buffers
    char small_buf[5];
    
    // This should fit
    int len = sprintf1(small_buf, "Hi", (void*)0);
    TEST_MESSAGE(len == 2 && strcmp(small_buf, "Hi") == 0, "Small buffer - fits");
    printf("  Small buffer fit: '%s' (len=%d)\n", small_buf, len);
    
    // Test null termination
    TEST_MESSAGE(small_buf[2] == '\0', "Small buffer null terminated");
    
    // Test with buffer boundaries (should not overflow)
    len = sprintf1(small_buf, "Test", (void*)0);
    printf("  Buffer boundary: '%s' (len=%d, buffer size=5)\n", small_buf, len);
    TEST_MESSAGE(len == 4, "Buffer boundary respected");
}

int main() {
    printf("\n=== String Library Test Suite ===\n");
    
    total_tests = 0;
    passed_tests = 0;
    
    // Test standard string functions (from xv6)
    test_memcpy_cases();
    test_memset_cases();  
    test_strcmp_cases();
    test_strlen_cases();
    test_strcpy_cases();
    
    // Test custom functions
    test_sprintf0_cases();
    test_sprintf1_cases();
    test_sprintf2_cases();
    test_sprintf3_cases();
    test_character_functions();
    test_buffer_safety();
    
    printf("\n=== TEST SUMMARY ===\n");
    printf("Total tests: %d\n", total_tests);
    printf("Passed: %d\n", passed_tests);
    printf("Failed: %d\n", total_tests - passed_tests);
    
    if (passed_tests == total_tests) {
        printf("🎉 ALL TESTS PASSED! 🎉\n");
    } else {
        printf("⚠️  SOME TESTS FAILED ⚠️\n");
    }
    
    exit(0);
}

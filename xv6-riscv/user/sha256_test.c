// sha256_test.c - Test program for SHA-256 implementation
#include "kernel/types.h"
#include "user/user.h"
#include "sha256.h"

// Helper function to print hash in hexadecimal
static void print_hash(const unsigned char hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%02x", hash[i]);
    }
}

// Helper function to compare two hashes
static int compare_hash(const unsigned char hash1[32], const unsigned char hash2[32]) {
    for (int i = 0; i < 32; i++) {
        if (hash1[i] != hash2[i]) {
            return 0;
        }
    }
    return 1;
}

// Convert hex string to byte array
static void hex_to_bytes(const char *hex, unsigned char *bytes) {
    for (int i = 0; i < 32; i++) {
        unsigned char high = hex[i * 2];
        unsigned char low = hex[i * 2 + 1];
        
        high = (high >= '0' && high <= '9') ? high - '0' : high - 'a' + 10;
        low = (low >= '0' && low <= '9') ? low - '0' : low - 'a' + 10;
        
        bytes[i] = (high << 4) | low;
    }
}

// Test function
static void run_test(const char *name, const char *input, const char *expected_hex) {
    unsigned char hash[32];
    unsigned char expected[32];
    
    printf("Test: %s\n", name);
    printf("Input: \"%s\"\n", input);
    
    // Compute hash
    sha256_hash((const unsigned char *)input, strlen(input), hash);
    
    // Convert expected hex to bytes
    hex_to_bytes(expected_hex, expected);
    
    // Print results
    printf("Expected: %s\n", expected_hex);
    printf("Computed: ");
    print_hash(hash);
    printf("\n");
    
    // Compare
    if (compare_hash(hash, expected)) {
        printf("Result: PASS\n\n");
    } else {
        printf("Result: FAIL\n\n");
    }
}

int main(int argc, char *argv[]) {
    printf("SHA-256 Implementation Test Suite\n");
    printf("==================================\n\n");
    
    // Test 1: Empty string
    run_test("Empty string", "", 
             "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    
    // Test 2: Single character
    run_test("Single character", "a",
             "ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb");
    
    // Test 3: Short string
    run_test("Short string", "hello world",
             "b94d27b9934d3e08a52e52d7da7dabfac484efe37a5380ee9088f7ace2efcde9");
    
    // Test 4: Block boundary (63 bytes)
    run_test("Block boundary", "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456",
             "60d0ba2d3510c243f1b619dac382d6a7dee50eb02f871e59c1066f728c7bd802");
    
    // Test 5: Multi-block string
    run_test("Multi-block string", 
             "The quick brown fox jumps over the lazy dog. This is a longer test string that spans multiple blocks.",
             "65dab9c0a2772f0ea4654aabc5cb63c83a6ee018249ef5d104bed2ad7141a9e1");
    
    printf("All tests completed!\n");
    
    exit(0);
}

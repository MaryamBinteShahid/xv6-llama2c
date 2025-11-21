// sha256.c - SHA-256 implementation for xv6
#include "kernel/types.h"
#include "user/user.h"
#include "user/sha256.h"

// SHA-256 constants (first 32 bits of fractional parts of cube roots of first 64 primes)
static const uint K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

// SHA-256 initial hash values (first 32 bits of fractional parts of square roots of first 8 primes)
static const uint H0[8] = {
    0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
};

// Right rotate operation
#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

// SHA-256 logical functions
#define CH(x, y, z) (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x) (ROTR(x, 2) ^ ROTR(x, 13) ^ ROTR(x, 22))
#define EP1(x) (ROTR(x, 6) ^ ROTR(x, 11) ^ ROTR(x, 25))
#define SIG0(x) (ROTR(x, 7) ^ ROTR(x, 18) ^ ((x) >> 3))
#define SIG1(x) (ROTR(x, 17) ^ ROTR(x, 19) ^ ((x) >> 10))

// Process a single 512-bit block
static void sha256_transform(uint state[8], const unsigned char block[64]) {
    uint W[64];
    uint a, b, c, d, e, f, g, h;
    uint t1, t2;
    int i;

    // Prepare message schedule
    for (i = 0; i < 16; i++) {
        W[i] = ((uint)block[i * 4] << 24) |
               ((uint)block[i * 4 + 1] << 16) |
               ((uint)block[i * 4 + 2] << 8) |
               ((uint)block[i * 4 + 3]);
    }
    
    for (i = 16; i < 64; i++) {
        W[i] = SIG1(W[i - 2]) + W[i - 7] + SIG0(W[i - 15]) + W[i - 16];
    }

    // Initialize working variables
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    f = state[5];
    g = state[6];
    h = state[7];

    // Main compression loop
    for (i = 0; i < 64; i++) {
        t1 = h + EP1(e) + CH(e, f, g) + K[i] + W[i];
        t2 = EP0(a) + MAJ(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    // Add compressed chunk to current hash value
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

// Main SHA-256 hashing function
void sha256_hash(const unsigned char *data, unsigned int len, unsigned char hash[32]) {
    uint state[8];
    unsigned char block[64];
    unsigned int i, j;
    uint bitlen_high, bitlen_low;
    uint total_len = len;

    // Initialize hash values
    for (i = 0; i < 8; i++) {
        state[i] = H0[i];
    }

    // Process complete 64-byte blocks
    for (i = 0; i + 64 <= len; i += 64) {
        sha256_transform(state, data + i);
    }

    // Prepare final block(s) with padding
    j = 0;
    while (i < len) {
        block[j++] = data[i++];
    }

    // Append the '1' bit (0x80 = 10000000 in binary)
    block[j++] = 0x80;

    // If not enough space for length, pad this block and create a new one
    if (j > 56) {
        while (j < 64) {
            block[j++] = 0x00;
        }
        sha256_transform(state, block);
        j = 0;
    }

    // Pad with zeros until 56 bytes
    while (j < 56) {
        block[j++] = 0x00;
    }

    // Append original message length in bits as 64-bit big-endian
    bitlen_high = (total_len >> 29);  // Upper 32 bits of bit length
    bitlen_low = (total_len << 3);    // Lower 32 bits of bit length
    
    block[56] = (bitlen_high >> 24) & 0xFF;
    block[57] = (bitlen_high >> 16) & 0xFF;
    block[58] = (bitlen_high >> 8) & 0xFF;
    block[59] = bitlen_high & 0xFF;
    block[60] = (bitlen_low >> 24) & 0xFF;
    block[61] = (bitlen_low >> 16) & 0xFF;
    block[62] = (bitlen_low >> 8) & 0xFF;
    block[63] = bitlen_low & 0xFF;

    // Process final block
    sha256_transform(state, block);

    // Produce final hash value (big-endian)
    for (i = 0; i < 8; i++) {
        hash[i * 4] = (state[i] >> 24) & 0xFF;
        hash[i * 4 + 1] = (state[i] >> 16) & 0xFF;
        hash[i * 4 + 2] = (state[i] >> 8) & 0xFF;
        hash[i * 4 + 3] = state[i] & 0xFF;
    }
}

// Helper function to print hash in hexadecimal
static void print_hash(const unsigned char hash[32]) {
    for (int i = 0; i < 32; i++) {
        printf("%x%x", (hash[i] >> 4) & 0xF, hash[i] & 0xF);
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
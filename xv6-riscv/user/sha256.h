
// sha256.h - SHA-256 cryptographic hash function for xv6
#ifndef SHA256_H
#define SHA256_H

// SHA-256 produces a 32-byte (256-bit) hash
#define SHA256_HASH_SIZE 32

// Main hashing function
// data: input data to hash
// len: length of input data in bytes
// hash: output buffer (must be at least 32 bytes)
void sha256_hash(const unsigned char *data, unsigned int len, unsigned char hash[32]);

#endif // SHA256_H
#ifndef UDP_CLIENT_H
#define UDP_CLIENT_H

#include "kernel/types.h"

// Protocol constants
#define METADATA_REQUEST  0x01
#define METADATA_RESPONSE 0x02
#define DATA_REQUEST      0x03
#define DATA_PACKET       0x04
#define ERROR             0x05

#define FILE_WEIGHTS     0
#define FILE_TOKENIZER   1
#define PACKET_SIZE      1024
#define MAX_RETRIES      3
#define TIMEOUT_COUNT    100000000

// FIX: Use the correct IP format - split into octets
#define SERVER_IP (192 << 24 | 168 << 16 | 100 << 8 | 10) // 192.168.100.10
#define SERVER_PORT 9999
#define CLIENT_PORT 8888

// File metadata structure
struct file_metadata {
    uint file_size;
    uint total_packets;
    unsigned char checksum[32];
};

// Byte order conversion helpers
static inline uint16 ntohs(uint16 x) {
    return ((x & 0xFF00) >> 8) | ((x & 0x00FF) << 8);
}

static inline uint ntohl(uint x) {
    return ((x & 0xFF000000) >> 24) | ((x & 0x00FF0000) >> 8) |
           ((x & 0x0000FF00) << 8) | ((x & 0x000000FF) << 24);
}

static inline uint16 htons(uint16 x) { return ntohs(x); }
static inline uint htonl(uint x) { return ntohl(x); }

// Base protocol functions
int request_file_metadata(int file_id, struct file_metadata *meta);
char* download_file(int file_id, struct file_metadata *meta);

// LLM-specific wrapper functions
char* fetch_model_weights(uint *size_out);
char* fetch_tokenizer(uint *size_out);

#endif

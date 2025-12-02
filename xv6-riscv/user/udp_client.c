#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "udp_client.h"
#include "sha256.h"

void simple_timeout() {
    for (volatile int i = 0; i < TIMEOUT_COUNT; i++) {
        // Busy wait
    }
}

// FIX: Updated with correct system call signatures
int send_request(unsigned char *request, int req_len, 
                 unsigned char *response, int max_resp_len) {
    int retries = 0;
    
    // FIX: bind() takes only port number
    if (bind(CLIENT_PORT) < 0) {
        printf("bind(%d) failed\n", CLIENT_PORT);
        return -1;
    }
    
    while (retries < MAX_RETRIES) {
        // FIX: Correct send() parameters based on user.h declaration:
        // int send(uint16, uint32, uint16, char *, uint32);
        // Parameters: sport, dip, dport, data, datalen
        if (send(CLIENT_PORT, SERVER_IP, SERVER_PORT, (char*)request, req_len) < 0) {
            printf("send failed (attempt %d)\n", retries + 1);
            retries++;
            simple_timeout();
            continue;
        }
        
//        printf("Request sent, waiting for response...\n");
        
        // FIX: Correct recv() parameters based on user.h declaration:
        // int recv(uint16, uint32*, uint16*, char *, uint32);
        // Parameters: dport, sip, sport, buf, buflen
        uint src_ip;
        uint16 src_port;
        int bytes = recv(CLIENT_PORT, &src_ip, &src_port, (char*)response, max_resp_len);
        
//        printf("recv returned: %d bytes\n", bytes);
        
        if (bytes > 0) {
//            printf("Received from: IP=%x, port=%d\n", src_ip, src_port);
            if (src_ip == SERVER_IP && src_port == SERVER_PORT) {
                return bytes;  // Success
            } else {
                printf("Unexpected source: %x:%d\n", src_ip, src_port);
            }
        } else {
            printf("No response received\n");
        }
        
        retries++;
        printf("Retrying... (%d/%d)\n", retries, MAX_RETRIES);
        simple_timeout();
    }
    
    return -1;  // All retries failed
}

int request_file_metadata(int file_id, struct file_metadata *meta) {
    unsigned char request[12];
    unsigned char response[100];
    
    printf("Requesting metadata for file %d\n", file_id);
    
    // Build metadata request - use raw values (xv6 is little-endian)
    uint16 seq_num = 1;
    uint data_len = 0;
    uint extra = 0;
    
    request[0] = METADATA_REQUEST;
    request[1] = file_id;
    *(uint16*)(request + 2) = seq_num;
    *(uint*)(request + 4) = data_len;
    *(uint*)(request + 8) = extra;
    
    printf("Sending metadata request...\n");
    int bytes = send_request(request, 12, response, sizeof(response));
    
    if (bytes < 0) {
        printf("send_request failed completely\n");
        return -1;
    }
    
    printf("Received %d bytes in response\n", bytes);
    
    // FIXED: Debug - Print raw response bytes properly
    printf("Raw response bytes: ");
    int i;
    for(i = 0; i < bytes && i < 64; i++) {
        printf("%x ", response[i]);
    }
    printf("\n");
    
    if (bytes < 48) {
        printf("Metadata response too short: %d (expected at least 48)\n", bytes);
        return -1;
    }
    
    // Parse metadata response
    unsigned char type = response[0];
    printf("Response type: %d\n", type);
    
    if (type != METADATA_RESPONSE) {
        printf("Unexpected response type: %d (expected %d)\n", type, METADATA_RESPONSE);
        return -1;
    }
    
    // FIXED: Use correct offsets based on server packet structure
    // Server sends: [12-byte header] + [4-byte file_size] + [4-byte total_packets] + [32-byte checksum]
    meta->file_size = *(uint*)(response + 12);    // Bytes 12-15: file_size
    meta->total_packets = *(uint*)(response + 16); // Bytes 16-19: total_packets
    memcpy(meta->checksum, response + 20, 32);    // Bytes 20-51: checksum
    
    printf("File metadata: size=%d (0x%x), packets=%d (0x%x)\n", 
           meta->file_size, meta->file_size, 
           meta->total_packets, meta->total_packets);
    
    return 0;
}

char* download_file(int file_id, struct file_metadata *meta) {
    printf("Starting download of file %d, size=%d\n", file_id, meta->file_size);
    
    // FIX: Add validation to prevent page faults
    if (meta->file_size <= 0 || meta->file_size > 100000000) {
        printf("Invalid file size: %d\n", meta->file_size);
        return 0;
    }
    
    // Allocate buffer for entire file
    char *file_data = malloc(meta->file_size);
    if (!file_data) {
        printf("Failed to allocate %d bytes\n", meta->file_size);
        return 0;
    }
    
    // Track received packets
    char *received = malloc(meta->total_packets);
    if (!received) {
        printf("Failed to allocate received tracker\n");
        free(file_data);
        return 0;
    }
    memset(received, 0, meta->total_packets);
    
    printf("Downloading %d packets...\n", meta->total_packets);
    
    int packets_received = 0;
    uint16 seq_num = 2;
    
    while (packets_received < meta->total_packets) {
        // Find next missing packet
        int packet_index = -1;
        for (int i = 0; i < meta->total_packets; i++) {
            if (!received[i]) {
                packet_index = i;
                break;
            }
        }
        
        if (packet_index == -1) break;
        
//        printf("Requesting packet %d/%d\n", packet_index + 1, meta->total_packets);
        
        // Request specific packet
        unsigned char request[12];
        unsigned char response[8 + 4 + PACKET_SIZE];
        
        // Build DATA_REQUEST - use raw values (little-endian)
        uint16 net_seq = seq_num++;
        uint net_data_len = 0;
        uint net_packet_index = packet_index;
        
        request[0] = DATA_REQUEST;
        request[1] = file_id;
        *(uint16*)(request + 2) = net_seq;
        *(uint*)(request + 4) = net_data_len;
        *(uint*)(request + 8) = net_packet_index;
        
        int bytes = send_request(request, 12, response, sizeof(response));
        if (bytes < 12) {
            printf("Failed to get packet %d (bytes=%d)\n", packet_index, bytes);
            continue;
        }
        
        // Parse DATA_PACKET response
        unsigned char type = response[0];
        if (type != DATA_PACKET) {
            printf("Unexpected packet type: %d (expected %d)\n", type, DATA_PACKET);
            continue;
        }
        
        // FIXED: Read packet index from correct offset
        uint resp_packet_index = *(uint*)(response + 8);  // Bytes 8-11: packet_index
        
//        printf("Requested packet %d, received packet %d\n", 
//               packet_index, resp_packet_index);
        
        if (resp_packet_index != packet_index) {
            printf("Packet index mismatch: expected %d, got %d (0x%x)\n", 
                   packet_index, resp_packet_index, resp_packet_index);
            continue;
        }
        
        // Copy data to file buffer
        int data_start = 12;  // Data starts after the 12-byte header
        int data_len = bytes - data_start;
        int file_offset = packet_index * PACKET_SIZE;
        
        // Don't copy beyond file size
        if (file_offset + data_len > meta->file_size) {
            data_len = meta->file_size - file_offset;
        }
        
        // Add bounds check
        if (file_offset < 0 || file_offset >= meta->file_size) {
            printf("Invalid file offset: %d\n", file_offset);
            continue;
        }
        
        memcpy(file_data + file_offset, response + data_start, data_len);
        received[packet_index] = 1;
        packets_received++;
        
        // FIXED: Use integer arithmetic for percentage
  //      if (packets_received % 10 == 0 || packets_received == meta->total_packets) {
//            int percent = (packets_received * 100) / meta->total_packets;
//            printf("Progress: %d/%d packets (%d%%)\n", 
//                   packets_received, meta->total_packets, percent);
    //    }
    }
    
    free(received);
    
    if (packets_received == meta->total_packets) {
        printf("Download complete: %d packets\n", packets_received);
        return file_data;
    } else {
        printf("Download incomplete: %d/%d packets\n", 
               packets_received, meta->total_packets);
        free(file_data);
        return 0;
    }
}
char* fetch_model_weights(uint *size_out) {
    printf("Fetching model weights...\n");
    
    struct file_metadata meta;
    if (request_file_metadata(FILE_WEIGHTS, &meta) < 0) {
        printf("Failed to get weights metadata\n");
        return 0;
    }
    
    char *data = download_file(FILE_WEIGHTS, &meta);
    if (!data) {
        printf("Failed to download weights\n");
        return 0;
    }
    
    // Verify checksum
    unsigned char computed_hash[32];
    sha256_hash((unsigned char*)data, meta.file_size, computed_hash);
    
    if (memcmp(computed_hash, meta.checksum, 32) != 0) {
        printf("Weights checksum verification failed!\n");
        free(data);
        return 0;
    }
    
    printf("Weights checksum verified successfully\n");
    *size_out = meta.file_size;
    return data;
}

char* fetch_tokenizer(uint *size_out) {
    printf("Fetching tokenizer...\n");
    
    struct file_metadata meta;
    if (request_file_metadata(FILE_TOKENIZER, &meta) < 0) {
        printf("Failed to get tokenizer metadata\n");
        return 0;
    }
    
    char *data = download_file(FILE_TOKENIZER, &meta);
    if (!data) {
        printf("Failed to download tokenizer\n");
        return 0;
    }
    
    // Verify checksum
    unsigned char computed_hash[32];
    sha256_hash((unsigned char*)data, meta.file_size, computed_hash);
    
    if (memcmp(computed_hash, meta.checksum, 32) != 0) {
        printf("Tokenizer checksum verification failed!\n");
        free(data);
        return 0;
    }
    
    printf("Tokenizer checksum verified successfully\n");
    *size_out = meta.file_size;
    return data;
}


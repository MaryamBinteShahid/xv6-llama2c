#!/usr/bin/env python3
"""
Simple UDP test server - LITTLE ENDIAN for xv6
"""

import socket
import struct
import time

def test_server():
    server = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    server.bind(('localhost', 9999))
    print("Test server listening on localhost:9999 (LITTLE ENDIAN)")
    print("Waiting for packets from xv6...")
    
    try:
        while True:
            data, addr = server.recvfrom(1024)
            print(f"Received {len(data)} bytes from {addr}")
            
            if len(data) >= 12:
                # Parse as LITTLE ENDIAN (xv6 format)
                type_, file_id, seq_num, data_len, extra = struct.unpack('<BBHII', data[:12])
                print(f"Parsed: type={type_}, file_id={file_id}, seq={seq_num}, len={data_len}, extra={extra}")
                
                # Send response in LITTLE ENDIAN
                if type_ == 0x01:  # METADATA_REQUEST
                    print("Sending metadata response...")
                    
                    # Use realistic values
                    file_size = 1048576  # 1MB = 1024 * 1024
                    total_packets = 1024
                    checksum = b'\x01' * 32  # dummy checksum (not all zeros)
                    
                    # DEBUG: Print what we're sending
                    print(f"Sending: file_size={file_size} (0x{file_size:08x}), packets={total_packets}")
                    
                    # Build response - ensure proper alignment
                    header = struct.pack('<BBHII', 0x02, file_id, seq_num, 40, 0)
                    metadata = struct.pack('<II', file_size, total_packets)
                    response = header + metadata + checksum
                    
                    # DEBUG: Print the raw bytes
                    print(f"Response bytes: {response.hex()}")
                    print(f"Header (12 bytes): {header.hex()}")
                    print(f"Metadata (8 bytes): {metadata.hex()}")
                    print(f"File_size in metadata: {struct.unpack('<I', metadata[0:4])[0]}")
                    
                    server.sendto(response, addr)
                    print(f"Sent metadata: size={file_size}, packets={total_packets}\n")
                    
            else:
                print(f"Packet too short: {len(data)} bytes")
            
    except KeyboardInterrupt:
        print("\nServer stopped")

if __name__ == "__main__":
    test_server()

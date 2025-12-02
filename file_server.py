#!/usr/bin/env python3
"""
UDP File Server for OS Fall 2025 Project - Milestone 3
Optimized version for better performance with xv6
"""

import socket
import struct
import hashlib
import os
import sys
import time
from threading import Lock
import argparse

# Protocol constants
METADATA_REQUEST  = 0x01
METADATA_RESPONSE = 0x02
DATA_REQUEST      = 0x03
DATA_PACKET       = 0x04
ERROR             = 0x05

FILE_WEIGHTS   = 0
FILE_TOKENIZER = 1

PACKET_SIZE = 1024  # 1KB per data packet

class FileServer:
    def __init__(self, host='0.0.0.0', port=9999, weights_file='stories15M.bin', tokenizer_file='tokenizer.bin'):
        self.host = host
        self.port = port
        self.weights_file = weights_file
        self.tokenizer_file = tokenizer_file
        
        # Create socket with larger buffer
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 64 * 1024)  # 64KB buffer
        self.socket.bind((host, port))
        
        # Statistics and state
        self.stats_lock = Lock()
        self.request_count = 0
        self.packet_count = 0
        self.start_time = time.time()
        
        # Create test files if they don't exist
        self.create_test_files()
        
        # Load files and precompute metadata
        print("Loading files into memory...")
        self.files = {
            FILE_WEIGHTS: self.load_file(weights_file),
            FILE_TOKENIZER: self.load_file(tokenizer_file)
        }
        
        # Precompute all data packets for faster serving
        print("Precomputing data packets...")
        self.precomputed_packets = {}
        for file_id in [FILE_WEIGHTS, FILE_TOKENIZER]:
            self.precomputed_packets[file_id] = self.precompute_file_packets(file_id)
        
        print("=" * 60)
        print("UDP File Server - OS Fall 2025 Project")
        print("=" * 60)
        print(f"Listening on: {host}:{port}")
        print(f"Files loaded:")
        for file_id, (data, checksum, total_packets) in self.files.items():
            name = "weights" if file_id == FILE_WEIGHTS else "tokenizer"
            print(f"  {name}: {len(data):,} bytes, {total_packets} packets")
        print("Ready for client connections...")
        print("=" * 60)
    
    def create_test_files(self):
        """Create test files if they don't exist"""
        if not os.path.exists(self.weights_file):
            print(f"Creating test weights file {self.weights_file} (1.5MB)...")
            with open(self.weights_file, 'wb') as f:
                # Write predictable pattern for easy verification
                for i in range(1536):  # 1.5MB of data (1536 * 1024 = 1.5MB)
                    chunk = bytes([(i + j) % 256 for j in range(1024)])
                    f.write(chunk)
        
        if not os.path.exists(self.tokenizer_file):
            print(f"Creating test tokenizer file {self.tokenizer_file} (100KB)...")
            with open(self.tokenizer_file, 'wb') as f:
                # Simple tokenizer data pattern
                for i in range(100):  # 100KB
                    chunk = bytes([i % 256] * 1024)
                    f.write(chunk)
    
    def load_file(self, filename):
        """Load file and compute metadata"""
        try:
            with open(filename, 'rb') as f:
                data = f.read()
            
            checksum = hashlib.sha256(data).digest()
            total_packets = (len(data) + PACKET_SIZE - 1) // PACKET_SIZE
            
            return data, checksum, total_packets
            
        except FileNotFoundError:
            print(f"ERROR: File '{filename}' not found!")
            sys.exit(1)
        except Exception as e:
            print(f"ERROR loading {filename}: {e}")
            sys.exit(1)
    
    def precompute_file_packets(self, file_id):
        """Precompute all data packets for a file for faster serving"""
        file_data, _, total_packets = self.files[file_id]
        packets = []
        
        for packet_index in range(total_packets):
            # Calculate chunk boundaries
            start = packet_index * PACKET_SIZE
            end = min(start + PACKET_SIZE, len(file_data))
            chunk_data = file_data[start:end]
            
            # Pad with zeros if this is the last packet and it's short
            if len(chunk_data) < PACKET_SIZE:
                chunk_data += b'\x00' * (PACKET_SIZE - len(chunk_data))
            
            # FIXED: Use little-endian for xv6 compatibility
            # Header: type, file_id, 0, data_len=1028 (1024 data + 4 index), packet_index
            header = struct.pack('<BBHII', 
                               DATA_PACKET, file_id, 0, 1028, packet_index)
            
            packets.append(header + chunk_data)
        
        return packets
    
    def create_metadata_response(self, file_id, seq_num):
        """Create METADATA_RESPONSE packet"""
        file_data, checksum, total_packets = self.files[file_id]
        file_size = len(file_data)
        
        # FIXED: Use little-endian for xv6 compatibility
        # Header: type, file_id, seq_num, data_len=40, extra=0
        header = struct.pack('<BBHII', 
                           METADATA_RESPONSE, file_id, seq_num, 40, 0)
        # Body: file_size, total_packets, checksum
        body = struct.pack('<II', file_size, total_packets) + checksum
        
        return header + body
    
    def handle_metadata_request(self, file_id, seq_num, client_addr):
        """Handle METADATA_REQUEST"""
        if file_id not in [FILE_WEIGHTS, FILE_TOKENIZER]:
            print(f"Invalid file ID: {file_id}")
            return
        
        file_name = "weights" if file_id == FILE_WEIGHTS else "tokenizer"
        print(f"[METADATA] Client requested {file_name} (seq={seq_num})")
        
        response = self.create_metadata_response(file_id, seq_num)
        self.socket.sendto(response, client_addr)
        
        with self.stats_lock:
            self.request_count += 1
    
    def handle_data_request(self, file_id, seq_num, packet_index, client_addr):
        """Handle DATA_REQUEST - optimized using precomputed packets"""
        if file_id not in [FILE_WEIGHTS, FILE_TOKENIZER]:
            return
        
        file_data, _, total_packets = self.files[file_id]
        file_name = "weights" if file_id == FILE_WEIGHTS else "tokenizer"
        
        if packet_index >= total_packets:
            print(f"Invalid packet index: {packet_index} (max: {total_packets-1})")
            return
        
        # Use precomputed packet for faster response
        response = self.precomputed_packets[file_id][packet_index]
        
        # FIXED: Update sequence number using little-endian
        # Update sequence number in the packet (bytes 2-4)
        updated_response = response[:2] + struct.pack('<H', seq_num) + response[4:]
        
        self.socket.sendto(updated_response, client_addr)
        
        with self.stats_lock:
            self.packet_count += 1
            
            # Print progress less frequently to reduce overhead
            if self.packet_count % 500 == 0:
                elapsed = time.time() - self.start_time
                rate = self.packet_count / elapsed if elapsed > 0 else 0
#//                print(f"[STATS] Packets sent: {self.packet_count}, "
#//                      f"Requests: {self.request_count}, Rate: {rate:.1f} pkt/sec")
    
    def handle_request(self, data, client_addr):
        """Parse and handle incoming client request - optimized"""
        try:
            # Parse common header (first 12 bytes)
            if len(data) < 12:
                print(f"Packet too short: {len(data)} bytes")
                return
            
            # FIXED: Use little-endian for parsing
            type_, file_id, seq_num, data_len, extra = struct.unpack('<BBHII', data[:12])
            
            # Dispatch based on message type
            if type_ == METADATA_REQUEST:
                self.handle_metadata_request(file_id, seq_num, client_addr)
                
            elif type_ == DATA_REQUEST:
                # 'extra' field contains the packet_index in DATA_REQUEST
                self.handle_data_request(file_id, seq_num, extra, client_addr)
                
        except struct.error as e:
            print(f"Failed to parse packet: {e}")
        except Exception as e:
            print(f"Error handling request: {e}")
    
    def print_stats(self):
        """Print server statistics"""
        elapsed = time.time() - self.start_time
        with self.stats_lock:
            print("\n" + "=" * 60)
            print("SERVER STATISTICS:")
            print(f"Uptime: {elapsed:.1f} seconds")
            print(f"Total requests: {self.request_count}")
            print(f"Total packets sent: {self.packet_count}")
            if elapsed > 0:
                print(f"Average rate: {self.packet_count/elapsed:.1f} packets/sec")
            print("=" * 60)
    
    def run(self):
        """Main server loop - optimized for performance"""
        print("Server started. Press Ctrl+C to stop.")
        
        try:
            while True:
                # Use timeout to allow periodic stats printing
                self.socket.settimeout(1.0)
                try:
                    data, addr = self.socket.recvfrom(1500)
                    self.handle_request(data, addr)
                except socket.timeout:
                    # Timeout occurred, check if we should print stats
                    continue
                    
        except KeyboardInterrupt:
            print("\nShutdown signal received...")
        except Exception as e:
            print(f"Server error: {e}")
        finally:
            self.print_stats()
            self.socket.close()
            print("Server stopped.")

def main():
    parser = argparse.ArgumentParser(description='UDP File Server for xv6')
    parser.add_argument('--host', default='localhost', help='Host to bind to')
    parser.add_argument('--port', type=int, default=9999, help='Port to bind to')
    parser.add_argument('--weights', default='stories15M.bin', help='Weights file path')
    parser.add_argument('--tokenizer', default='tokenizer.bin', help='Tokenizer file path')
    
    args = parser.parse_args()
    
    server = FileServer(
        host=args.host,
        port=args.port,
        weights_file=args.weights,
        tokenizer_file=args.tokenizer
    )
    server.run()

if __name__ == "__main__":
    main()

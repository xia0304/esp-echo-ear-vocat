#!/usr/bin/env python3
"""Extract and inspect assets.bin files"""
import struct
import sys
import json

def extract_assets(bin_path, output_dir=None):
    with open(bin_path, 'rb') as f:
        data = f.read()

    # Header: total_files(4) + checksum(4) + combined_data_length(4)
    total_files = struct.unpack_from('<I', data, 0)[0]
    checksum = struct.unpack_from('<I', data, 4)[0]
    data_length = struct.unpack_from('<I', data, 8)[0]

    print(f'Total files: {total_files}')
    print(f'Checksum: {checksum}')
    print(f'Data length: {data_length}')
    print(f'File size: {len(data)}')
    print()

    # MMAP table starts at offset 12
    # Each entry: 32 bytes name + 4 bytes size + 4 bytes offset + 2 bytes width + 2 bytes height = 44 bytes
    table_start = 12
    entry_size = 44

    files = []
    for i in range(total_files):
        entry_offset = table_start + i * entry_size
        name_raw = data[entry_offset:entry_offset+32]
        name = name_raw.split(b'\x00')[0].decode('utf-8', errors='replace')
        file_size = struct.unpack_from('<I', data, entry_offset+32)[0]
        file_offset = struct.unpack_from('<I', data, entry_offset+36)[0]
        width = struct.unpack_from('<H', data, entry_offset+40)[0]
        height = struct.unpack_from('<H', data, entry_offset+42)[0]
        files.append((name, file_size, file_offset, width, height))
        print(f'{name:40s} size={file_size:>8d}  offset={file_offset:>8d}  {width}x{height}')

    # Extract index.json if present
    for name, size, offset, w, h in files:
        if name == 'index.json':
            data_start = table_start + total_files * entry_size + offset + 2
            json_data = data[data_start:data_start+size]
            print()
            print('=== index.json content ===')
            parsed = json.loads(json_data)
            print(json.dumps(parsed, indent=2, ensure_ascii=False))
            break

    # Extract all files if output_dir specified
    if output_dir:
        import os
        os.makedirs(output_dir, exist_ok=True)
        for name, size, offset, w, h in files:
            data_start = table_start + total_files * entry_size + offset + 2
            file_data = data[data_start:data_start+size]
            out_path = os.path.join(output_dir, name)
            with open(out_path, 'wb') as f:
                f.write(file_data)
            print(f'Extracted: {name} -> {out_path}')

if __name__ == '__main__':
    if len(sys.argv) < 2:
        print("Usage: extract_assets.py <assets.bin> [output_dir]")
        sys.exit(1)
    bin_path = sys.argv[1]
    output_dir = sys.argv[2] if len(sys.argv) > 2 else None
    extract_assets(bin_path, output_dir)

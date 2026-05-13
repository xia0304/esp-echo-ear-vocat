#!/usr/bin/env python3
"""
Merge server emote asset pack with project-specific .eaf files.

Usage:
    python merge_emote_assets.py --server_bin <server_assets.bin> \
        --project_eaf_dir <path/to/emoji_large> \
        --project_emote_json <path/to/emote.json> \
        --output <merged_assets.bin>

Example:
    python merge_emote_assets.py ^
        --server_bin /tmp/server_emote_assets.bin ^
        --project_eaf_dir main/boards/esp_vocat/assets/emoji_large ^
        --project_emote_json main/boards/esp_vocat/assets/360_360/emote.json ^
        --output build/merged_expression_assets.bin
"""
import struct
import json
import os
import argparse
import shutil
import tempfile


def read_assets_bin(bin_path):
    """Read an assets.bin file and return parsed info."""
    with open(bin_path, 'rb') as f:
        data = f.read()

    total_files = struct.unpack_from('<I', data, 0)[0]
    checksum = struct.unpack_from('<I', data, 4)[0]
    data_length = struct.unpack_from('<I', data, 8)[0]

    table_start = 12
    entry_size = 44  # 32 name + 4 size + 4 offset + 2 width + 2 height

    files = {}
    for i in range(total_files):
        entry_offset = table_start + i * entry_size
        name_raw = data[entry_offset:entry_offset + 32]
        name = name_raw.split(b'\x00')[0].decode('utf-8', errors='replace')
        file_size = struct.unpack_from('<I', data, entry_offset + 32)[0]
        file_offset = struct.unpack_from('<I', data, entry_offset + 36)[0]

        # Data starts after 2-byte 0x5A5A prefix
        data_start = table_start + total_files * entry_size + file_offset + 2
        file_data = data[data_start:data_start + file_size]
        files[name] = file_data

    return files


def pack_assets_bin(files_dict, output_path, name_length=32):
    """Pack files into assets.bin format."""
    merged_data = bytearray()
    file_info_list = []

    for filename in sorted(files_dict.keys()):
        file_data = files_dict[filename]
        file_info_list.append((filename, len(merged_data), len(file_data)))
        merged_data.extend(b"\x5A" * 2)
        merged_data.extend(file_data)

    total_files = len(file_info_list)
    mmap_table = bytearray()

    for file_name, offset, file_size in file_info_list:
        fixed_name = file_name.ljust(name_length, '\0')[:name_length]
        mmap_table.extend(fixed_name.encode('utf-8'))
        mmap_table.extend(file_size.to_bytes(4, byteorder='little'))
        mmap_table.extend(offset.to_bytes(4, byteorder='little'))
        mmap_table.extend(b'\x00\x00')  # width = 0
        mmap_table.extend(b'\x00\x00')  # height = 0

    combined_data = mmap_table + merged_data
    combined_checksum = sum(combined_data) & 0xFFFF
    combined_data_length = len(combined_data).to_bytes(4, byteorder='little')
    header_data = (
        total_files.to_bytes(4, byteorder='little') +
        combined_checksum.to_bytes(4, byteorder='little')
    )
    final_data = header_data + combined_data_length + combined_data

    with open(output_path, 'wb') as f:
        f.write(final_data)

    return total_files


def main():
    parser = argparse.ArgumentParser(description='Merge server and project emote assets')
    parser.add_argument('--server_bin', required=True, help='Path to server assets.bin')
    parser.add_argument('--project_eaf_dir', required=True, help='Path to project emoji_large directory')
    parser.add_argument('--project_emote_json', required=True, help='Path to project emote.json')
    parser.add_argument('--output', required=True, help='Output merged assets.bin path')
    args = parser.parse_args()

    # 1. Read server assets
    print(f"Reading server assets: {args.server_bin}")
    server_files = read_assets_bin(args.server_bin)
    print(f"  Server has {len(server_files)} files")

    # 2. Read project emote.json to know which .eaf files are needed
    with open(args.project_emote_json, 'r', encoding='utf-8') as f:
        project_emotes = json.load(f)

    # Collect unique .eaf source files from project
    project_eaf_files = set()
    for emote in project_emotes:
        if 'src' in emote:
            project_eaf_files.add(emote['src'])

    print(f"  Project emote.json has {len(project_emotes)} emotes, {len(project_eaf_files)} unique .eaf files")

    # 3. Merge: start with server files, add/override with project files
    merged = dict(server_files)

    added_count = 0
    overridden_count = 0
    for eaf_name in sorted(project_eaf_files):
        eaf_path = os.path.join(args.project_eaf_dir, eaf_name)
        if not os.path.exists(eaf_path):
            print(f"  WARNING: {eaf_name} not found in {args.project_eaf_dir}, skipping")
            continue

        with open(eaf_path, 'rb') as f:
            eaf_data = f.read()

        if eaf_name in merged:
            overridden_count += 1
            print(f"  OVERRIDDEN: {eaf_name} ({len(eaf_data)} bytes)")
        else:
            added_count += 1
            print(f"  ADDED: {eaf_name} ({len(eaf_data)} bytes)")

        merged[eaf_name] = eaf_data

    # 4. Also add icon .bin files from project if not in server
    for fname in os.listdir(args.project_eaf_dir):
        if fname.endswith('.bin'):
            fpath = os.path.join(args.project_eaf_dir, fname)
            if fname not in merged:
                with open(fpath, 'rb') as f:
                    merged[fname] = f.read()
                added_count += 1
                print(f"  ADDED icon: {fname}")

    # 5. Rebuild index.json with merged emote list
    # Start from server index.json, extend with project emotes
    server_index = json.loads(merged['index.json'].decode('utf-8'))

    # Build a set of existing emote names
    existing_emotes = {e['name'] for e in server_index.get('emoji_collection', [])}

    # Add project emotes that don't exist in server
    for emote in project_emotes:
        emote_name = emote['emote']
        if emote_name not in existing_emotes:
            entry = {
                "name": emote_name,
                "file": emote['src'],
                "eaf": {
                    "loop": emote.get('loop', True),
                    "fps": emote.get('fps', 20)
                }
            }
            server_index['emoji_collection'].append(entry)
            print(f"  ADDED emote to index: {emote_name} -> {emote['src']}")
        else:
            # Update file reference if overridden
            for entry in server_index['emoji_collection']:
                if entry['name'] == emote_name:
                    entry['file'] = emote['src']
                    if 'eaf' in entry:
                        entry['eaf']['loop'] = emote.get('loop', entry['eaf'].get('loop', True))
                        entry['eaf']['fps'] = emote.get('fps', entry['eaf'].get('fps', 20))
                    break

    # Add project icon files to icon_collection if not present
    existing_icons = {i['name'] for i in server_index.get('icon_collection', [])}
    for fname in os.listdir(args.project_eaf_dir):
        if fname.endswith('.bin'):
            icon_name = os.path.splitext(fname)[0]
            if icon_name not in existing_icons:
                server_index.setdefault('icon_collection', []).append({
                    "name": icon_name,
                    "file": fname
                })
                print(f"  ADDED icon to index: {icon_name}")

    merged['index.json'] = json.dumps(server_index, indent=2, ensure_ascii=False).encode('utf-8')

    # 6. Pack merged assets
    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    total = pack_assets_bin(merged, args.output)
    print(f"\nMerged assets written to: {args.output}")
    print(f"  Total files: {total}")
    print(f"  Added: {added_count}, Overridden: {overridden_count}")
    print(f"  Total emotes in index: {len(server_index.get('emoji_collection', []))}")


if __name__ == '__main__':
    main()

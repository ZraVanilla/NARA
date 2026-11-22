#!/usr/bin/env python3
"""
Helper script to merge ESP32-S3 firmware binaries into a single image
suitable for Wokwi simulation and single-file flashing.
"""

import os
import sys

def merge_bins():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    build_dir = os.path.join(script_dir, "build")

    bootloader = os.path.join(build_dir, "bootloader", "bootloader.bin")
    partitions = os.path.join(build_dir, "partition_table", "partition-table.bin")
    app = os.path.join(build_dir, "nara-esp32.bin")
    storage = os.path.join(build_dir, "storage.bin")
    output = os.path.join(build_dir, "nara-esp32-merged.bin")

    offsets = [
        (0x0, bootloader),
        (0x8000, partitions),
        (0x10000, app),
    ]

    # Include storage if available
    if os.path.exists(storage):
        offsets.append((0x410000, storage))

    # Calculate required size
    max_offset = 0
    for offset, filepath in offsets:
        if not os.path.exists(filepath):
            print(f"Warning: file not found: {filepath}")
            continue
        size = os.path.getsize(filepath)
        if offset + size > max_offset:
            max_offset = offset + size

    print(f"Generating merged flash image ({max_offset / (1024*1024):.2f} MB)...")
    # Initialize with 0xFF (flash erased state)
    data = bytearray([0xFF] * max_offset)

    for offset, filepath in offsets:
        if not os.path.exists(filepath):
            continue
        with open(filepath, "rb") as f:
            content = f.read()
            data[offset:offset+len(content)] = content
            print(f"  Merged {os.path.basename(filepath)} at 0x{offset:06X} ({len(content)} bytes)")

    with open(output, "wb") as f:
        f.write(data)

    print(f"Successfully generated: {output}")

if __name__ == "__main__":
    merge_bins()

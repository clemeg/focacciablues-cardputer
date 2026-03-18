#!/usr/bin/env python3
"""
Split map_data.h into SD card binary files and a stripped-down header.

Reads the monolithic map_data.h, extracts border/state/river/lake arrays
into .bin files for SD card loading, and generates a new map_data.h that
only retains coastData, coastDataLow, and cityList in firmware.
"""

import os
import re
import struct

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INPUT = os.path.join(REPO, "src", "map_data.h")
OUTPUT_DIR = os.path.join(REPO, "sdcard", "cardputer-sos", "maps")
OUTPUT_HEADER = os.path.join(REPO, "src", "map_data.h")

# Arrays to extract to SD card .bin files
SD_ARRAYS = {
    "borderData": "borders.bin",
    "stateData": "states.bin",
    "riverData": "rivers.bin",
    "lakeData": "lakes.bin",
    "borderDataLow": "borders_low.bin",
}

# Arrays to keep in firmware
KEEP_ARRAYS = {"coastData", "coastDataLow"}


def parse_int16(val_str):
    """Parse a single int16 value from C source (decimal or hex)."""
    val_str = val_str.strip()
    if val_str.startswith("0x") or val_str.startswith("0X"):
        return int(val_str, 16)
    return int(val_str)


def extract_arrays(text):
    """Extract all PROGMEM int16_t arrays from the header text.

    Returns dict of array_name -> list of int values.
    Also returns line ranges for each array (start_line, end_line) for removal.
    """
    arrays = {}
    # Match: optional comments before, the array declaration, and body up to };
    pattern = re.compile(
        r'((?://[^\n]*\n)*)'                          # preceding comment lines
        r'static\s+const\s+int16_t\s+PROGMEM\s+(\w+)\s*\[\]\s*=\s*\{',
        re.MULTILINE
    )

    for m in pattern.finditer(text):
        name = m.group(2)
        # Find the closing };
        start = m.end()
        end = text.index("};", start)
        body = text[start:end]

        # Parse comma-separated values
        tokens = [t.strip() for t in body.split(",") if t.strip()]
        values = []
        for t in tokens:
            # Handle potential line-spanning, strip whitespace/newlines
            t = t.strip()
            if t:
                values.append(parse_int16(t))

        arrays[name] = values
        print(f"  Parsed {name}: {len(values)} values")

    return arrays


def write_bin(values, filepath):
    """Write int16_t values as little-endian binary."""
    os.makedirs(os.path.dirname(filepath), exist_ok=True)
    with open(filepath, "wb") as f:
        for v in values:
            # Convert to signed int16 (handle hex like 0x7FFE = 32766)
            if v > 32767:
                v -= 65536
            f.write(struct.pack("<h", v))
    size = os.path.getsize(filepath)
    print(f"  Wrote {filepath}")
    print(f"    {len(values)} values, {size:,} bytes ({size/1024:.1f} KB)")


def generate_stripped_header(input_path, output_path, arrays_to_remove):
    """Generate a new map_data.h with specified arrays removed."""
    with open(input_path, "r") as f:
        lines = f.readlines()

    out_lines = []
    skip = False
    skip_comments = []

    i = 0
    while i < len(lines):
        line = lines[i]

        # Check if this line starts a comment block for an array we want to remove
        # Look ahead to see if upcoming lines declare a removed array
        if line.startswith("//") and not skip:
            # Collect comment lines and check if they precede a removed array
            comment_block = [line]
            j = i + 1
            while j < len(lines) and lines[j].startswith("//"):
                comment_block.append(lines[j])
                j += 1

            # Check if the line after comments is a removed array
            if j < len(lines):
                arr_match = re.match(
                    r'static\s+const\s+int16_t\s+PROGMEM\s+(\w+)\s*\[\]',
                    lines[j]
                )
                if arr_match and arr_match.group(1) in arrays_to_remove:
                    # Skip the comment block and the array
                    skip = True
                    i = j  # jump to the array declaration line
                    continue

        # Check if this line declares an array to remove
        arr_match = re.match(
            r'static\s+const\s+int16_t\s+PROGMEM\s+(\w+)\s*\[\]',
            line
        )
        if arr_match and arr_match.group(1) in arrays_to_remove:
            skip = True

        if skip:
            if line.strip() == "};":
                skip = False
                # Skip blank line after };
                if i + 1 < len(lines) and lines[i + 1].strip() == "":
                    i += 2
                    continue
                i += 1
                continue
            i += 1
            continue

        out_lines.append(line)
        i += 1

    # Update the header comment with new size info
    # Recalculate total size from kept arrays
    with open(output_path, "w") as f:
        f.writelines(out_lines)

    total_lines = len(out_lines)
    print(f"  Wrote {output_path}")
    print(f"    {total_lines} lines (was {len(lines)} lines)")


def main():
    print(f"Reading {INPUT}...")
    with open(INPUT, "r") as f:
        text = f.read()

    print("\nParsing arrays...")
    arrays = extract_arrays(text)

    print(f"\nWriting SD card binary files to {OUTPUT_DIR}/")
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    for arr_name, bin_name in SD_ARRAYS.items():
        if arr_name in arrays:
            filepath = os.path.join(OUTPUT_DIR, bin_name)
            write_bin(arrays[arr_name], filepath)
        else:
            print(f"  WARNING: {arr_name} not found in header!")

    print(f"\nGenerating stripped map_data.h...")
    generate_stripped_header(INPUT, OUTPUT_HEADER, set(SD_ARRAYS.keys()))

    # Print summary
    print("\n=== Summary ===")
    total_sd = 0
    for arr_name, bin_name in SD_ARRAYS.items():
        if arr_name in arrays:
            size = len(arrays[arr_name]) * 2
            total_sd += size
            print(f"  {bin_name}: {size:,} bytes ({size/1024:.1f} KB)")
    print(f"  Total SD card map data: {total_sd:,} bytes ({total_sd/1024:.1f} KB)")

    total_fw = 0
    for name in KEEP_ARRAYS:
        if name in arrays:
            size = len(arrays[name]) * 2
            total_fw += size
            print(f"  {name} (firmware): {size:,} bytes ({size/1024:.1f} KB)")
    print(f"  Total firmware map data: {total_fw:,} bytes ({total_fw/1024:.1f} KB)")
    print(f"  Firmware savings: {total_sd:,} bytes ({total_sd/1024:.1f} KB) moved to SD")


if __name__ == "__main__":
    main()

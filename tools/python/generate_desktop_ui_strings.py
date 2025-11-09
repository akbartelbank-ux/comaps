#!/usr/bin/env python3
"""
Generate localized_types.txt from LocalizableTypes.strings

This script converts the iOS LocalizableTypes.strings file format to the desktop
localized_types.txt format by:
- Removing comments (/* ... */)
- Removing empty lines
- Converting from "key" = "value"; format to key=value format
- Removing unnecessary quotes and spaces
"""

import re
import os
import sys
from pathlib import Path

def parse_localizable_types_line(line):
    line = line.strip()
    if not line:
        return None
    
    if line.startswith('/*') or line.startswith('//') or line.startswith('/****'):
        return None
    
    # Match pattern: "key" = "value";
    match = re.match(r'^"([^"]+)"\s*=\s*"([^"]*)"\s*;?\s*$', line)
    if match:
        key = match.group(1)
        value = match.group(2)
        return (key, value)
    
    return None


def convert_to_localized_types(input_file, output_file):
    with open(input_file, 'r', encoding='utf-8') as f:
        lines = f.readlines()
    
    output_lines = []
    
    for line_num, line in enumerate(lines, 1):
        try:
            parsed = parse_localizable_types_line(line)
            if parsed:
                key, value = parsed
                output_lines.append(f"{key}={value}\n")
        except Exception as e:
            print(f"Warning: Error parsing line {line_num}: {e}")
            print(f"  Line content: {line.strip()}")
            continue
    
    with open(output_file, 'w', encoding='utf-8') as f:
        f.writelines(output_lines)
    
    print(f"Successfully converted {len(output_lines)} entries from '{input_file}' to '{output_file}'")


def main():
    input_file = Path('iphone/Maps/LocalizedStrings/en.lproj/LocalizableTypes.strings')
    output_file = Path('data/localized_types.txt')
    
    convert_to_localized_types(str(input_file), str(output_file))
    

if __name__ == '__main__':
    sys.exit(main())

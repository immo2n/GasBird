#!/usr/bin/env python3
"""
DO NOT RUN THIS IF YOU ALREADY UPLOADED TO THE DEVICES VIA USB, AS IT WILL INVALIDATE THEIR
EXISTING KEY!
generate_key.py — Generate a random AES-256 key and print it in both formats.

Usage:
    python3 generate_key.py

Copy the output into:
  - config.h       → OTA_AES_KEY
  - encrypt_firmware.py → KEY
"""

import os

key = os.urandom(32)

# C macro format for config.h
c_bytes = ", ".join(f"0x{b:02x}" for b in key)
print("=== config.h ===")
print(f"#define OTA_AES_KEY {{ {c_bytes} }}\n")

# Python list format for encrypt_firmware.py
py_rows = [key[i:i+8] for i in range(0, 32, 8)]
py_lines = ",\n    ".join(", ".join(f"0x{b:02x}" for b in row) for row in py_rows)
print("=== encrypt_firmware.py ===")
print(f"KEY = bytes([\n    {py_lines},\n])")

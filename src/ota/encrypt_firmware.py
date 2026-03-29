#!/usr/bin/env python3
"""
encrypt_firmware.py — AES-256-CBC encrypt a PlatformIO .bin for GasBird OTA.

Usage:
    python3 encrypt_firmware.py <version>                        # uses all defaults
    python3 encrypt_firmware.py <version> -o my.bin.enc         # custom output name
    python3 encrypt_firmware.py <version> --base-url https://...  # custom host

Requirements:
    pip install cryptography

The key MUST match OTA_AES_KEY in config.h.
Output format: [16-byte random IV] + [AES-256-CBC ciphertext]
"""

import sys
import os
import argparse
import json
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.backends import default_backend
from cryptography.hazmat.primitives import padding

# ---------------------------------------------------------------
# IMPORTANT: Keep this in sync with OTA_AES_KEY in config.h
# ---------------------------------------------------------------
KEY = bytes([
    0xd4, 0x1c, 0x59, 0xf6, 0x7e, 0x1a, 0x3e, 0x88,
    0xc8, 0x2e, 0xf4, 0xd0, 0x62, 0xeb, 0x34, 0x30,
    0x71, 0xf9, 0x2b, 0x6e, 0x17, 0xca, 0x07, 0xa5,
    0xa6, 0xde, 0xc9, 0xc3, 0x48, 0x37, 0x81, 0x4a,
])
# ---------------------------------------------------------------

DEFAULT_INPUT   = ".pio/build/esp32dev/firmware.bin"
DEFAULT_BASE_URL = "https://gasbird.vercel.app/fw"


def encrypt(input_path: str, output_path: str, version: str, url: str) -> None:
    with open(input_path, "rb") as f:
        plaintext = f.read()

    padder = padding.PKCS7(128).padder()
    padded = padder.update(plaintext) + padder.finalize()

    iv = os.urandom(16)
    cipher = Cipher(algorithms.AES(KEY), modes.CBC(iv), backend=default_backend())
    encryptor = cipher.encryptor()
    ciphertext = encryptor.update(padded) + encryptor.finalize()

    with open(output_path, "wb") as f:
        f.write(iv + ciphertext)

    plain_kb = len(plaintext) / 1024
    enc_kb = (len(iv) + len(ciphertext)) / 1024
    print(f"  input  : {input_path} ({plain_kb:.1f} KB)")
    print(f"  output : {output_path} ({enc_kb:.1f} KB)")

    manifest = {"version": version, "url": url, "size": len(plaintext)}
    print(f"\nmanifest.json:")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Encrypt GasBird firmware for OTA delivery."
    )
    parser.add_argument("version",
                        help="firmware version, e.g. 1.0.1")
    parser.add_argument("-i", "--input", default=DEFAULT_INPUT,
                        help=f"input .bin (default: {DEFAULT_INPUT})")
    parser.add_argument("-o", "--output", default=None,
                        help="output filename (default: firmware-<version>.bin.enc)")
    parser.add_argument("--base-url", default=DEFAULT_BASE_URL,
                        help=f"base URL for hosted file (default: {DEFAULT_BASE_URL})")
    parser.add_argument("--url", default=None,
                        help="full URL override (overrides --base-url)")

    args = parser.parse_args()

    output = args.output or f"firmware-{args.version}.bin.enc"
    url = args.url or f"{args.base_url.rstrip('/')}/{output}"

    print(f"Encrypting firmware v{args.version}...")
    encrypt(args.input, output, args.version, url)

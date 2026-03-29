#!/usr/bin/env bash
set -e

REPO_DIR="$(cd "$(dirname "$0")" && pwd)"
SERVER_FW_DIR="/home/immo2n/Desktop/GasBird-Server/public/fw"
MANIFEST="$SERVER_FW_DIR/manifest.json"
CONFIG="$REPO_DIR/src/config.h"
BIN=".pio/build/esp32dev/firmware.bin"

# --- Read version from config.h ---
FW_VERSION=$(grep -oP '#define FIRMWARE_VERSION "\K[^"]+' "$CONFIG")

# --- Read current deployed version from manifest ---
DEPLOYED_VERSION=$(python3 -c "import json; print(json.load(open('$MANIFEST'))['version'])")

echo "Firmware version : $FW_VERSION"
echo "Deployed version : $DEPLOYED_VERSION"
echo ""

if [ "$FW_VERSION" = "$DEPLOYED_VERSION" ]; then
  echo "✗ Version $FW_VERSION is already deployed."
  echo "  Update FIRMWARE_VERSION in src/config.h before shipping."
  exit 1
fi

echo "→ Compiling v$FW_VERSION..."
cd "$REPO_DIR"
pio run

echo ""
echo "→ Encrypting firmware..."
OUTPUT_FILE="gasbird-${FW_VERSION}.bin.enc"
ENCRYPT_OUT=$(mktemp)

# Remove old .bin.enc, write new one directly into server folder
rm -f "$SERVER_FW_DIR"/*.bin.enc

python3 src/ota/encrypt_firmware.py "$FW_VERSION" \
  -i "$BIN" \
  -o "$SERVER_FW_DIR/$OUTPUT_FILE" \
  | tee "$ENCRYPT_OUT"

# Extract the manifest JSON block and write it
python3 -c "
import re, sys
out = open('$ENCRYPT_OUT').read()
m = re.search(r'manifest\.json:\n(\{.*?\})', out, re.DOTALL)
if m: open('$MANIFEST', 'w').write(m.group(1))
else: sys.exit('Could not parse manifest from encrypt output')
"
rm "$ENCRYPT_OUT"

echo ""
echo "→ Deploying to server..."
echo "  Written  : $SERVER_FW_DIR/$OUTPUT_FILE"
echo "  Manifest : $MANIFEST"
echo ""

# --- Git commit & push in server repo ---
cd "$SERVER_FW_DIR/../.."   # root of GasBird-Server
git add public/fw/

read -rp "Push to server? (y/N) " confirm
if [[ ! "$confirm" =~ ^[Yy]$ ]]; then
  echo "Aborted. Files are staged but not pushed."
  exit 0
fi

git commit -m "firmware: release v${FW_VERSION} (was v${DEPLOYED_VERSION})"
git push

echo ""
echo "✓ Shipped GasBird v$FW_VERSION"

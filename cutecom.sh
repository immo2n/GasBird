#!/bin/bash

# === CONFIGURATION ===
MAC="C8:C9:A3:C9:C0:1A"
PORT="/dev/rfcomm0"
CHANNEL="1"
BAUD="115200"

echo "Releasing old RFCOMM binding..."
sudo rfcomm release $PORT 2>/dev/null

echo "Binding Bluetooth serial..."
sudo rfcomm bind $PORT $MAC $CHANNEL

echo "Launching CuteCom..."
sudo cutecom
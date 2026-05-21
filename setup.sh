#!/bin/bash
# setup.sh - Unix setup script for downloading toolchain and dependencies

echo "Bootstrapping PlatformIO environment for ESP32-C6 Exoskeleton Firmware..."

# Check if platformio is installed
if ! command -v pio &> /dev/null
then
    echo "PlatformIO CLI (pio) could not be found."
    echo "Please install it via 'pip install platformio' or use the VSCode extension."
    exit 1
fi

echo "Running PlatformIO environment setup..."
# Run build command to trigger toolchain and library downloads
pio run --environment esp32-c6 -t clean
pio pkg install

echo "Setup Complete. Dependencies and Toolchains downloaded successfully."

#!/bin/bash
# Build and optionally run the Cardputer SOS native simulator
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

cmake "$SCRIPT_DIR" 2>&1 | grep -v "^--"
make -j$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) 2>&1

echo ""
echo "Build successful! Run with: ./sim/build/cardputer_sim"

if [ "$1" = "--run" ] || [ "$1" = "-r" ]; then
    echo ""
    exec "$BUILD_DIR/cardputer_sim"
fi

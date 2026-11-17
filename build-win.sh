#!/bin/bash
# Builds the Windows x86 .exe on Linux.
# Requires: sudo apt install gcc-mingw-w64-i686 g++-mingw-w64-i686 cmake

set -e

BUILD_DIR="${BUILD_DIR:-build-win}"

for tool in i686-w64-mingw32-gcc i686-w64-mingw32-g++ i686-w64-mingw32-windres; do
    if ! command -v "$tool" &>/dev/null; then
        echo "ERROR: $tool not found"
        echo "Install: sudo apt install gcc-mingw-w64-i686 g++-mingw-w64-i686"
        exit 1
    fi
done

cmake -S . -B "$BUILD_DIR" \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_SYSTEM_PROCESSOR=i686 \
    -DCMAKE_C_COMPILER=i686-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=i686-w64-mingw32-g++ \
    -DCMAKE_RC_COMPILER=i686-w64-mingw32-windres \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=OFF
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo ""
echo "Build succeeded: $BUILD_DIR/ctr_native.exe"
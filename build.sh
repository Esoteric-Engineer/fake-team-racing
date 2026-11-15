#!/bin/bash
# CTR Native Build Script (Linux)
# Requires gcc-multilib and X11/GL/ALSA dev packages

set -e

if ! command -v gcc &>/dev/null; then
    echo "ERROR: gcc not found"
    echo "Install: sudo apt install gcc-multilib"
    echo "         sudo apt install libx11-dev libxext-dev libgl1-mesa-dev libasound2-dev libudev-dev libdbus-1-dev"
    echo "Native PipeWire/PulseAudio audio (recommended):"
    echo "         sudo apt install libpipewire-0.3-dev:i386 libpulse-dev:i386"
    exit 1
fi

PKG_CONFIG_ARGS=()
for pc in i686-linux-gnu-pkg-config i386-linux-gnu-pkg-config; do
    if command -v "$pc" &>/dev/null; then
        PKG_CONFIG_ARGS=(-DPKG_CONFIG_EXECUTABLE="$(command -v "$pc")")
        break
    fi
done
if [ ${#PKG_CONFIG_ARGS[@]} -eq 0 ] && [ -z "$PKG_CONFIG_LIBDIR" ]; then
    for dir in /usr/lib/i386-linux-gnu/pkgconfig /usr/lib32/pkgconfig; do
        if [ -d "$dir" ]; then
            export PKG_CONFIG_LIBDIR="$dir:/usr/share/pkgconfig"
            break
        fi
    done
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_FLAGS="-m32" -DCMAKE_EXE_LINKER_FLAGS="-m32" "${PKG_CONFIG_ARGS[@]}"
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure

echo ""
echo "Build succeeded: build/ctr_native"

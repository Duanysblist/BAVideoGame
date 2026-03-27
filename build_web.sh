#!/bin/bash
#
# Build script for Bionic Apocalypse WebAssembly build
#
# Prerequisites:
#   1. Install Emscripten SDK:
#      git clone https://github.com/emscripten-core/emsdk.git
#      cd emsdk
#      ./emsdk install latest
#      ./emsdk activate latest
#
#   2. Source the Emscripten environment before running this script:
#      source /path/to/emsdk/emsdk_env.sh
#
# Usage:
#   bash build_web.sh
#
# Output:
#   web/bionic_apocalypse_main.html  (open this in a browser)
#   web/bionic_apocalypse_main.js
#   web/bionic_apocalypse_main.wasm
#   web/bionic_apocalypse_main.data  (bundled assets)

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

# Check that emcc is available
if ! command -v emcc &> /dev/null; then
    echo "Error: emcc not found. Please install and activate the Emscripten SDK first."
    echo ""
    echo "  git clone https://github.com/emscripten-core/emsdk.git"
    echo "  cd emsdk"
    echo "  ./emsdk install latest"
    echo "  ./emsdk activate latest"
    echo "  source ./emsdk_env.sh"
    echo ""
    echo "Then run this script again."
    exit 1
fi

# Download SDL2_gfx source if not present
VENDOR_DIR="$SCRIPT_DIR/vendor/SDL2_gfx"
if [ ! -f "$VENDOR_DIR/SDL2_gfxPrimitives.c" ]; then
    echo "-- Downloading SDL2_gfx source files..."
    mkdir -p "$VENDOR_DIR"
    BASE_URL="https://raw.githubusercontent.com/ferzkopp/SDL2_gfx/master"
    for f in SDL2_gfxPrimitives.c SDL2_gfxPrimitives.h SDL2_rotozoom.c SDL2_rotozoom.h SDL2_gfxPrimitives_font.h; do
        echo "   Fetching $f..."
        curl -sfL "$BASE_URL/$f" -o "$VENDOR_DIR/$f"
        if [ ! -s "$VENDOR_DIR/$f" ]; then
            echo "Error: Failed to download $f"
            rm -rf "$VENDOR_DIR"
            exit 1
        fi
    done
    echo "-- SDL2_gfx source downloaded to $VENDOR_DIR"
fi

# Create build directory
BUILD_DIR="$SCRIPT_DIR/build_web"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Run CMake with Emscripten toolchain
echo "-- Configuring with Emscripten..."
emcmake cmake "$SCRIPT_DIR" -DCMAKE_BUILD_TYPE=Release

# Build
echo "-- Building..."
emmake make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

# Copy output to web/ directory
WEB_DIR="$SCRIPT_DIR/web"
mkdir -p "$WEB_DIR"
cp bionic_apocalypse_main.html "$WEB_DIR/index.html"
cp bionic_apocalypse_main.js "$WEB_DIR/"
cp bionic_apocalypse_main.wasm "$WEB_DIR/"
cp bionic_apocalypse_main.data "$WEB_DIR/"

echo ""
echo "========================================"
echo " Build complete!"
echo "========================================"
echo ""
echo " To test locally:"
echo "   cd $WEB_DIR"
echo "   python3 -m http.server 8080"
echo "   Open http://localhost:8080 in your browser"
echo ""
echo " To deploy:"
echo "   Upload the contents of $WEB_DIR to any static hosting:"
echo "   - GitHub Pages"
echo "   - Netlify"
echo "   - itch.io"
echo "   - Vercel"
echo ""

#!/bin/bash
#
# OBS Alpha Packer Build Script (macOS)
#
# Usage:
#   ./build.sh              # Build only
#   ./build.sh install      # Build and install to OBS plugins directory
#

set -e

# M12: Check cmake exists
command -v cmake >/dev/null 2>&1 || { echo "Error: cmake is required but not found. Install it first."; exit 1; }

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# H7: Extract version from CMakeLists.txt
VERSION=$(grep "^project(" "$SCRIPT_DIR/CMakeLists.txt" | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' || echo "1.0.0")
BUILD_DIR="${SCRIPT_DIR}/build"
OBS_APP_PATH="${OBS_APP_PATH:-/Applications/OBS.app}"
INSTALL_DIR="$HOME/Library/Application Support/obs-studio/plugins"

# Check if OBS is installed
if [ ! -d "$OBS_APP_PATH" ]; then
    echo "Error: OBS.app not found at $OBS_APP_PATH"
    echo "Set OBS_APP_PATH environment variable to your OBS installation."
    exit 1
fi

echo "=== Building OBS Alpha Packer ==="
echo "OBS Path: $OBS_APP_PATH"

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DOBS_APP_PATH="$OBS_APP_PATH"

# Build
cmake --build . --config Release --parallel

echo ""
echo "=== Build Complete ==="

# Install if requested
if [ "$1" = "install" ]; then
    echo ""
    echo "=== Installing to OBS Plugins Directory ==="
    echo "Install Path: $INSTALL_DIR"

    mkdir -p "$INSTALL_DIR"

    # Remove old installation
    rm -rf "$INSTALL_DIR/obs-alpha-packer.plugin"

    # Create plugin bundle structure
    PLUGIN_DIR="$INSTALL_DIR/obs-alpha-packer.plugin/Contents"
    mkdir -p "$PLUGIN_DIR/MacOS"
    mkdir -p "$PLUGIN_DIR/Resources/locale"

    # Copy binary
    if [ -d "obs-alpha-packer.plugin" ]; then
        cp "obs-alpha-packer.plugin/Contents/MacOS/obs-alpha-packer" "$PLUGIN_DIR/MacOS/"
        cp "obs-alpha-packer.plugin/Contents/Info.plist" "$PLUGIN_DIR/"
    else
        cp libobs-alpha-packer.so "$PLUGIN_DIR/MacOS/obs-alpha-packer" 2>/dev/null || \
        cp obs-alpha-packer.so "$PLUGIN_DIR/MacOS/obs-alpha-packer" 2>/dev/null || \
        cp obs-alpha-packer "$PLUGIN_DIR/MacOS/obs-alpha-packer"

        # Create Info.plist
        cat > "$PLUGIN_DIR/Info.plist" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key>
    <string>obs-alpha-packer</string>
    <key>CFBundleIdentifier</key>
    <string>com.github.obs-alpha-packer</string>
    <key>CFBundleName</key>
    <string>obs-alpha-packer</string>
    <key>CFBundlePackageType</key>
    <string>BNDL</string>
    <key>CFBundleVersion</key>
    <string>$VERSION</string>
</dict>
</plist>
EOF
    fi

    # Copy resources (directly to Resources/, NOT Resources/data/)
    cp "$SCRIPT_DIR/data/alpha-packer.effect" "$PLUGIN_DIR/Resources/"
    cp "$SCRIPT_DIR/data/locale/"*.ini "$PLUGIN_DIR/Resources/locale/"

    echo "Installed: obs-alpha-packer.plugin"
    echo ""
    echo "=== Installation Complete ==="
    echo "Restart OBS to load the plugin."
fi

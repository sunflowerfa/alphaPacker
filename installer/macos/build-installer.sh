#!/bin/bash
#
# OBS Alpha Packer macOS Installer Builder
#
# Usage:
#   ./build-installer.sh              # Build installer
#   ./build-installer.sh --skip-build # Use existing build
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="$PROJECT_DIR/build"
OUTPUT_DIR="$SCRIPT_DIR/output"
STAGING_DIR="$SCRIPT_DIR/staging"
VERSION="1.5.2"
IDENTIFIER="com.github.obs-alpha-packer"
PKG_NAME="OBS-Alpha-Packer-${VERSION}.pkg"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo_info() { echo -e "${GREEN}[INFO]${NC} $1"; }
echo_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }
echo_error() { echo -e "${RED}[ERROR]${NC} $1"; }

# Parse arguments
SKIP_BUILD=false
while [[ $# -gt 0 ]]; do
    case $1 in
        --skip-build)
            SKIP_BUILD=true
            shift
            ;;
        *)
            echo_error "Unknown option: $1"
            exit 1
            ;;
    esac
done

echo "=== OBS Alpha Packer macOS Installer Builder ==="
echo "Version: $VERSION"
echo ""

# Check for required tools
if ! command -v pkgbuild &> /dev/null; then
    echo_error "pkgbuild not found. Please install Xcode Command Line Tools."
    exit 1
fi

if ! command -v productbuild &> /dev/null; then
    echo_error "productbuild not found. Please install Xcode Command Line Tools."
    exit 1
fi

# Build plugin if not skipping
if [ "$SKIP_BUILD" = false ]; then
    echo_info "Building plugin..."
    cd "$PROJECT_DIR"
    ./build.sh
else
    echo_info "Skipping build, using existing build directory..."
fi

# Find the built plugin
PLUGIN_BINARY=""
if [ -d "$BUILD_DIR/obs-alpha-packer.plugin" ]; then
    PLUGIN_BINARY="$BUILD_DIR/obs-alpha-packer.plugin/Contents/MacOS/obs-alpha-packer"
elif [ -f "$BUILD_DIR/libobs-alpha-packer.so" ]; then
    PLUGIN_BINARY="$BUILD_DIR/libobs-alpha-packer.so"
elif [ -f "$BUILD_DIR/obs-alpha-packer.so" ]; then
    PLUGIN_BINARY="$BUILD_DIR/obs-alpha-packer.so"
elif [ -f "$BUILD_DIR/obs-alpha-packer" ]; then
    PLUGIN_BINARY="$BUILD_DIR/obs-alpha-packer"
fi

if [ -z "$PLUGIN_BINARY" ] || [ ! -f "$PLUGIN_BINARY" ]; then
    echo_error "Built plugin not found in $BUILD_DIR"
    echo_error "Please run ./build.sh first or check build output."
    exit 1
fi

echo_info "Found plugin: $PLUGIN_BINARY"

# Clean and create staging directory
echo_info "Preparing staging directory..."
rm -rf "$STAGING_DIR"
mkdir -p "$STAGING_DIR/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin/Contents/MacOS"
mkdir -p "$STAGING_DIR/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin/Contents/Resources/locale"

# Copy plugin files
echo_info "Copying plugin files..."

# Copy binary
cp "$PLUGIN_BINARY" "$STAGING_DIR/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin/Contents/MacOS/obs-alpha-packer"

# Create Info.plist
cat > "$STAGING_DIR/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin/Contents/Info.plist" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key>
    <string>obs-alpha-packer</string>
    <key>CFBundleIdentifier</key>
    <string>$IDENTIFIER</string>
    <key>CFBundleName</key>
    <string>obs-alpha-packer</string>
    <key>CFBundlePackageType</key>
    <string>BNDL</string>
    <key>CFBundleVersion</key>
    <string>$VERSION</string>
    <key>CFBundleShortVersionString</key>
    <string>$VERSION</string>
</dict>
</plist>
EOF

# Copy resources
cp "$PROJECT_DIR/data/alpha-packer.effect" "$STAGING_DIR/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin/Contents/Resources/"
cp "$PROJECT_DIR/data/locale/"*.ini "$STAGING_DIR/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin/Contents/Resources/locale/"

# Create output directory
mkdir -p "$OUTPUT_DIR"

# Build component package
echo_info "Building component package..."
pkgbuild \
    --root "$STAGING_DIR" \
    --identifier "$IDENTIFIER" \
    --version "$VERSION" \
    --install-location "/" \
    --scripts "$SCRIPT_DIR/scripts" \
    "$OUTPUT_DIR/obs-alpha-packer-component.pkg"

# Build product package with distribution
echo_info "Building final installer package..."
productbuild \
    --distribution "$SCRIPT_DIR/Distribution.xml" \
    --resources "$SCRIPT_DIR/resources" \
    --package-path "$OUTPUT_DIR" \
    "$OUTPUT_DIR/$PKG_NAME"

# Clean up component package
rm "$OUTPUT_DIR/obs-alpha-packer-component.pkg"

# Clean up staging directory
rm -rf "$STAGING_DIR"

echo ""
echo "=== Build Complete ==="
echo_info "Installer created: $OUTPUT_DIR/$PKG_NAME"
echo ""
echo "To install, double-click the .pkg file or run:"
echo "  sudo installer -pkg \"$OUTPUT_DIR/$PKG_NAME\" -target /"
echo ""

# Also copy uninstall script to output
cp "$SCRIPT_DIR/uninstall.command" "$OUTPUT_DIR/"
chmod +x "$OUTPUT_DIR/uninstall.command"
echo_info "Uninstall script copied to: $OUTPUT_DIR/uninstall.command"

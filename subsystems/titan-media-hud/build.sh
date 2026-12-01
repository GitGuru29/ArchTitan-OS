#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "=== Building ArchTitan Media HUD ==="
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"
cmake ..
make -j"$(nproc)"

echo "=== Installing to airootfs ==="
mkdir -p "${SCRIPT_DIR}/../../airootfs/usr/local/bin"
mkdir -p "${SCRIPT_DIR}/../../airootfs/usr/bin"
# Keep the Quickshell dispatcher wrappers (used by Super+M, menu and hotzones)
# intact; the legacy native HUD is available under an explicit -native name.
cp -f "${BUILD_DIR}/titan-media-hud" "${SCRIPT_DIR}/../../airootfs/usr/local/bin/titan-media-hud-native"
cp -f "${BUILD_DIR}/titan-media-hud" "${SCRIPT_DIR}/../../airootfs/usr/bin/titan-media-hud-native"
chmod +x "${SCRIPT_DIR}/../../airootfs/usr/local/bin/titan-media-hud-native"
chmod +x "${SCRIPT_DIR}/../../airootfs/usr/bin/titan-media-hud-native"

echo "✓ Titan Media HUD built as titan-media-hud-native (wrappers preserved)."

#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "=== Building ArchTitan Workspace Mission Control HUD ==="
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"
cmake ..
make -j"$(nproc)"

echo "=== Installing to airootfs ==="
mkdir -p "${SCRIPT_DIR}/../../airootfs/usr/local/bin"
# The un-suffixed command is the Quickshell dispatcher wrapper used by the
# Super+Tab keybind, menu and hotzones. Never overwrite it with the legacy
# native HUD binary; install that under an explicit -native name instead.
cp -f "${BUILD_DIR}/titan-workspace-hud" "${SCRIPT_DIR}/../../airootfs/usr/local/bin/titan-workspace-hud-native"
chmod +x "${SCRIPT_DIR}/../../airootfs/usr/local/bin/titan-workspace-hud-native"

echo "✓ Titan Workspace HUD built as titan-workspace-hud-native (wrapper preserved)."

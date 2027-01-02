#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "=== Building Titan HWM Waybar Integration (titan-hwm-waybar) ==="
mkdir -p "${BUILD_DIR}"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"
ctest --test-dir "${BUILD_DIR}" --output-on-failure

echo "=== Staging stripped binary into airootfs ==="
DEST_DIR="${SCRIPT_DIR}/../../airootfs/usr/local/bin"
mkdir -p "${DEST_DIR}"
strip --strip-unneeded "${BUILD_DIR}/titan-hwm-waybar"
install -Dm755 "${BUILD_DIR}/titan-hwm-waybar" "${DEST_DIR}/titan-hwm-waybar"

echo "✓ titan-hwm-waybar built, tested, and staged into airootfs."

#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "=== Building ArchTitan Waybar C++ Components (titan-bar) ==="
mkdir -p "${BUILD_DIR}"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"
ctest --test-dir "${BUILD_DIR}" --output-on-failure

echo "=== Staging stripped binaries into airootfs ==="
DEST_DIR="${SCRIPT_DIR}/../../airootfs/usr/local/bin"
mkdir -p "${DEST_DIR}"
for bin in titan-bar-daemon titan-git-hud titan-cava; do
    strip --strip-unneeded "${BUILD_DIR}/${bin}"
    install -Dm755 "${BUILD_DIR}/${bin}" "${DEST_DIR}/${bin}"
done

echo "✓ ArchTitan Waybar C++ binaries built, tested, and staged into airootfs."

#!/usr/bin/env bash
# Titan Drivers — build, unit-test, and install into airootfs.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
AIROOT="${SCRIPT_DIR}/../../airootfs"
BIN="${BUILD_DIR}/titan-drivers"

echo "=== Building Titan Drivers (C++20) ==="
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "${BUILD_DIR}" -j"$(nproc)"

echo "=== Running unit tests ==="
ctest --test-dir "${BUILD_DIR}" --output-on-failure

echo "=== Installing into airootfs ==="
install -Dm755 "${BIN}" "${AIROOT}/usr/local/bin/titan-drivers"
install -Dm755 "${BIN}" "${AIROOT}/usr/bin/titan-drivers"
echo "  -> ${AIROOT}/usr/local/bin/titan-drivers"
echo "  -> ${AIROOT}/usr/bin/titan-drivers"


#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
AIROOT="${SCRIPT_DIR}/../../airootfs"

mkdir -p "${BUILD_DIR}"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"

install -Dm755 "${BUILD_DIR}/titan-tour" "${AIROOT}/usr/local/bin/titan-tour"
install -Dm755 "${BUILD_DIR}/titan-tour" "${AIROOT}/usr/bin/titan-tour"

echo "[*] titan-tour built and staged into airootfs/usr/{local/,}bin/titan-tour"


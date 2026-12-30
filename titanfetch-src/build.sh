#!/usr/bin/env bash
# TitanFetch — build & stage into airootfs.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
AIROOT="${SCRIPT_DIR}/../airootfs"

mkdir -p "${BUILD_DIR}"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"

install -Dm755 "${BUILD_DIR}/titanfetch" "${AIROOT}/usr/local/bin/titanfetch"
install -Dm755 "${BUILD_DIR}/titanfetch" "${AIROOT}/usr/bin/titanfetch"

echo "✓ titanfetch built and staged into airootfs/usr/{local/,}bin/titanfetch"


#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"

mkdir -p "${REPO_ROOT}/airootfs/usr/local/bin"
cp -f "${BUILD_DIR}/titan-sandboxd" "${REPO_ROOT}/airootfs/usr/local/bin/titan-sandboxd"
chmod +x "${REPO_ROOT}/airootfs/usr/local/bin/titan-sandboxd"

echo "✅ titan-sandboxd v2 built and installed to airootfs/usr/local/bin/titan-sandboxd"

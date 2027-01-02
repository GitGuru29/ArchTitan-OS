#!/usr/bin/env bash
# ==============================================================================
# build-staged.sh — Build, unit-test, and stage all native ArchTitan OS
# binaries and QML modules into airootfs/ before mkarchiso / USB sync.
# ==============================================================================
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${REPO_DIR}"

echo "==> [1/11] Building TitanUI (libTitanUI.so + ArchTitan.TitanUI)..."
bash titan-ui/build.sh

echo "==> [2/11] Building titan-shell & running panel tests..."
bash subsystems/titan-shell/build.sh
cmake -S subsystems/titan-shell/tests -B subsystems/titan-shell/tests/build -DCMAKE_BUILD_TYPE=Release
cmake --build subsystems/titan-shell/tests/build -j"$(nproc)"
ctest --test-dir subsystems/titan-shell/tests/build --output-on-failure

echo "==> [3/11] Building titan-tour..."
bash subsystems/titan-tour/build.sh

echo "==> [4/11] Building titan-powermenu..."
SKIP_HOST_INSTALL=1 bash subsystems/titan-powermenu/build.sh

echo "==> [5/11] Building archtitan-settings..."
bash archtitan-settings/build.sh

echo "==> [6/11] Building titan-focus (with unit tests)..."
bash subsystems/titan-focus/build.sh

echo "==> [7/11] Building titan-hotzones & titan-zone-osd..."
bash subsystems/titan-hotzones/build.sh

echo "==> [8/11] Building titanfetch..."
bash titanfetch-src/build.sh

echo "==> [9/11] Building titan-drivers (with unit tests)..."
bash subsystems/titan-drivers/build.sh

echo "==> [10/11] Building titan-hwm Waybar C++ telemetry bridge (with unit tests)..."
bash subsystems/titan-hwm/build.sh

echo "==> [11/11] Building & staging Titan Browser + Lethe Metasearch (when checked out)..."
if [ -f "subsystems/titan-browser/browser/CMakeLists.txt" ]; then
    cmake -S subsystems/titan-browser/browser -B subsystems/titan-browser/browser/build -DCMAKE_BUILD_TYPE=Release
    cmake --build subsystems/titan-browser/browser/build -j"$(nproc)"
    strip --strip-unneeded subsystems/titan-browser/browser/build/titan-browser
    install -Dm755 subsystems/titan-browser/browser/build/titan-browser airootfs/usr/local/bin/titan-browser
    install -Dm755 subsystems/titan-browser/browser/build/titan-browser airootfs/usr/bin/titan-browser
    install -Dm644 subsystems/titan-browser/browser/assets/titan-browser.desktop airootfs/usr/share/applications/titan-browser.desktop
    install -Dm644 subsystems/titan-browser/browser/assets/titan-browser.svg airootfs/usr/share/icons/hicolor/scalable/apps/titan-browser.svg
else
    echo "    -> subsystems/titan-browser/browser not checked out; keeping pre-staged titan-browser binary."
fi

if [ -f "subsystems/titan-browser/Cargo.toml" ]; then
    if command -v cargo >/dev/null 2>&1; then
        cargo build --manifest-path subsystems/titan-browser/Cargo.toml --release --bin lethe
        strip --strip-unneeded subsystems/titan-browser/target/release/lethe
        install -Dm755 subsystems/titan-browser/target/release/lethe airootfs/usr/local/bin/lethe
        install -Dm755 subsystems/titan-browser/target/release/lethe airootfs/usr/bin/lethe
    else
        echo "    [!] Warning: cargo not installed — skipping Rust lethe build (install 'rust' to compile /usr/local/bin/lethe)."
    fi
fi

if [ -f "titan-hwm-v3/CMakeLists.txt" ]; then
    echo "==> [optional] Building Titan Hardware Manager (THM v3)..."
    cmake -S titan-hwm-v3 -B titan-hwm-v3/build -DCMAKE_BUILD_TYPE=Release
    cmake --build titan-hwm-v3/build -j"$(nproc)"
    strip --strip-unneeded titan-hwm-v3/build/titan-hwm-daemon titan-hwm-v3/build/titan-hwm
    install -Dm755 titan-hwm-v3/build/titan-hwm-daemon airootfs/usr/local/bin/titan-hwm-daemon
    install -Dm755 titan-hwm-v3/build/titan-hwm-daemon airootfs/usr/bin/titan-hwm-daemon
    install -Dm755 titan-hwm-v3/build/titan-hwm        airootfs/usr/local/bin/titan-hwm
    if [ -f titan-hwm-v3/config/titan-hwm.conf ]; then
        install -Dm644 titan-hwm-v3/config/titan-hwm.conf airootfs/etc/titan-hwm/config
        install -Dm644 titan-hwm-v3/config/titan-hwm.conf airootfs/etc/skel/.config/titan-hwm/config
        install -Dm644 titan-hwm-v3/config/titan-hwm.conf airootfs/home/archtitan/.config/titan-hwm/config
        install -Dm644 titan-hwm-v3/config/titan-hwm.conf airootfs/root/.config/titan-hwm/config
    fi
else
    echo "==> [optional] THM private submodule not checked out; building ISO without THM binaries."
fi

echo "✓ All native binaries & QML modules built, tested, and staged into airootfs/."


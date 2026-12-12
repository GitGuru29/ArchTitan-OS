#!/usr/bin/env bash
# ==============================================================================
# install-titan-pm.sh — Build & stage native C++20 Titan-pm (titanpkg / tpac / tpac-tui)
#                       into airootfs/ (or a target root). Zero Python runtime on OS!
# ==============================================================================
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_DIR="$REPO_DIR/subsystems/titan-pm"
CPP_DIR="$SRC_DIR/cpp"
BUILD_DIR="$CPP_DIR/build"
TARGET_ROOT="${1:-$REPO_DIR/airootfs}"

if [[ ! -f "$CPP_DIR/CMakeLists.txt" ]]; then
    echo "[-] Error: subsystems/titan-pm/cpp not found."
    echo "    Run: git submodule update --init --recursive subsystems/titan-pm"
    exit 1
fi

echo "[*] Building native C++20 titanpkg (tpac / tpac-tui)..."
cmake -S "$CPP_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "[*] Staging native C++20 titanpkg -> $TARGET_ROOT"

# 1. Remove any legacy Python runtime library from target root
rm -rf "$TARGET_ROOT/usr/local/lib/titanpkg"

# 2. Install single native C++20 binary + symlinks (tpac & tpac-tui)
mkdir -p "$TARGET_ROOT/usr/local/bin"
install -m 0755 "$BUILD_DIR/titanpkg" "$TARGET_ROOT/usr/local/bin/titanpkg"
ln -sfn titanpkg "$TARGET_ROOT/usr/local/bin/tpac"
ln -sfn titanpkg "$TARGET_ROOT/usr/local/bin/tpac-tui"

# Desktop entry so users can launch TPAC TUI from Spotlight / App Menu
mkdir -p "$TARGET_ROOT/usr/share/applications"
cat > "$TARGET_ROOT/usr/share/applications/titanpkg-tui.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Titan Package Manager (tpac)
GenericName=Package Manager
Comment=Native C++20 interactive terminal app for managing ArchTitan OS packages
Exec=kitty --class tpac-tui --title "ArchTitan · TPAC" -e tpac-tui
Icon=system-software-install
Terminal=false
Categories=System;PackageManager;
Keywords=tpac;titanpkg;package;update;upgrade;install;archtitan;
DESKTOP
chmod 0644 "$TARGET_ROOT/usr/share/applications/titanpkg-tui.desktop"

# 3. Default configuration & ArchTitan repository definition
mkdir -p "$TARGET_ROOT/etc/titanpkg/repos.d"
install -m 0644 "$SRC_DIR/config/titanpkg.json" "$TARGET_ROOT/etc/titanpkg/titanpkg.json"
install -m 0644 "$SRC_DIR/config/repos.d/archtitan.json.example" "$TARGET_ROOT/etc/titanpkg/repos.d/archtitan.json"

# 4. Runtime state & cache directories
mkdir -p "$TARGET_ROOT/var/lib/titanpkg" "$TARGET_ROOT/var/cache/titanpkg"
if [[ "$TARGET_ROOT" == "$REPO_DIR/airootfs" ]]; then
    touch "$TARGET_ROOT/var/lib/titanpkg/.gitkeep" "$TARGET_ROOT/var/cache/titanpkg/.gitkeep"
fi

# 5. Shell completions (bash, fish, zsh)
mkdir -p \
    "$TARGET_ROOT/usr/share/bash-completion/completions" \
    "$TARGET_ROOT/usr/share/fish/vendor_completions.d" \
    "$TARGET_ROOT/usr/share/zsh/site-functions"

install -m 0644 "$SRC_DIR/completions/titanpkg.bash" "$TARGET_ROOT/usr/share/bash-completion/completions/titanpkg"
ln -sfn titanpkg "$TARGET_ROOT/usr/share/bash-completion/completions/tpac"

install -m 0644 "$SRC_DIR/completions/titanpkg.fish" "$TARGET_ROOT/usr/share/fish/vendor_completions.d/titanpkg.fish"
ln -sfn titanpkg.fish "$TARGET_ROOT/usr/share/fish/vendor_completions.d/tpac.fish"

install -m 0644 "$SRC_DIR/completions/_titanpkg" "$TARGET_ROOT/usr/share/zsh/site-functions/_titanpkg"

# 6. Manpage
mkdir -p "$TARGET_ROOT/usr/local/share/man/man1"
install -m 0644 "$SRC_DIR/docs/titanpkg.1" "$TARGET_ROOT/usr/local/share/man/man1/titanpkg.1"
ln -sfn titanpkg.1 "$TARGET_ROOT/usr/local/share/man/man1/tpac.1"

echo "[✓] Native C++20 titanpkg / tpac / tpac-tui staged cleanly into $TARGET_ROOT"

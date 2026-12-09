#!/usr/bin/env bash
# ==============================================================================
# install-titan-pm.sh — Stage Titan-pm (titanpkg / tpac) into airootfs/ (or a target root)
# ==============================================================================
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_DIR="$REPO_DIR/subsystems/titan-pm"
TARGET_ROOT="${1:-$REPO_DIR/airootfs}"

if [[ ! -d "$SRC_DIR/src/titanpkg" ]]; then
    echo "[-] Error: subsystems/titan-pm submodule not initialized."
    echo "    Run: git submodule update --init --recursive subsystems/titan-pm"
    exit 1
fi

echo "[*] Staging titanpkg (tpac) from $SRC_DIR -> $TARGET_ROOT"

# 1. Python package library (zero third-party deps)
rm -rf "$TARGET_ROOT/usr/local/lib/titanpkg/titanpkg"
mkdir -p "$TARGET_ROOT/usr/local/lib/titanpkg"
cp -R "$SRC_DIR/src/titanpkg" "$TARGET_ROOT/usr/local/lib/titanpkg/"
find "$TARGET_ROOT/usr/local/lib/titanpkg" -name '__pycache__' -type d -prune -exec rm -rf {} +

# 2. Standalone CLI launcher (/usr/local/bin/titanpkg + tpac symlink)
mkdir -p "$TARGET_ROOT/usr/local/bin"
cat > "$TARGET_ROOT/usr/local/bin/titanpkg" <<'LAUNCHER'
#!/usr/bin/env python3
"""ArchTitan OS production launcher for titanpkg / tpac."""
import sys

sys.path.insert(0, "/usr/local/lib/titanpkg")
from titanpkg.cli import main

if __name__ == "__main__":
    raise SystemExit(main())
LAUNCHER
chmod 0755 "$TARGET_ROOT/usr/local/bin/titanpkg"
ln -sfn titanpkg "$TARGET_ROOT/usr/local/bin/tpac"

cat > "$TARGET_ROOT/usr/local/bin/tpac-tui" <<'TUILAUNCHER'
#!/usr/bin/env bash
exec /usr/local/bin/tpac tui "$@"
TUILAUNCHER
chmod 0755 "$TARGET_ROOT/usr/local/bin/tpac-tui"

# Desktop entry so users can launch TPAC TUI from Spotlight / App Menu
mkdir -p "$TARGET_ROOT/usr/share/applications"
cat > "$TARGET_ROOT/usr/share/applications/titanpkg-tui.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Titan Package Manager (tpac)
GenericName=Package Manager
Comment=Interactive terminal app for managing ArchTitan OS subsystems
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

echo "[✓] titanpkg / tpac staged cleanly into $TARGET_ROOT"


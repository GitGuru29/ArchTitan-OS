#!/usr/bin/env bash
# ==============================================================================
# sync-to-pen.sh — Synchronize recent ArchTitan OS modifications to USB Pen Drive
# ==============================================================================
set -euo pipefail

PEN_ROOT="${1:-/run/media/msfvenom/ARCHTITAN}"
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

echo "═══════════════════════════════════════════════════════════════"
echo "  ArchTitan OS — USB Pen Drive Synchronizer"
echo "═══════════════════════════════════════════════════════════════"
echo "[*] Target mount : $PEN_ROOT"
echo "[*] Source repo  : $REPO_DIR"

if [ ! -d "$PEN_ROOT/usr/local/bin" ]; then
    echo "[-] Error: ArchTitan root filesystem not found at $PEN_ROOT"
    echo "    Make sure the USB drive is mounted. Run:"
    echo "    udisksctl mount -b /dev/disk/by-label/ARCHTITAN"
    exit 1
fi

echo ""
echo "[1/3] Copying system binaries to $PEN_ROOT/usr/local/bin/..."
BINARIES=(
    "qs"
    "quickshell"
    "titan-shell"
    "titan-quicksettings"
    "titan-qs-start"
    "titan-bar-daemon"
    "titan-browser-launch"
    "titan-cycle-power"
    "titan-workspace-hud"
    "titan-adaptive-wallpaper"
    "archtitan-settings"
    "titan-set-wallpaper"
    "titan-wallpaper-restore"
    "titan-wallpaper-picker"
    "titan-media-hud"
    "titan-theme"
    "titan-tour"
    "titan-ai"
    "titan-ai-kitty"
    "titanfetch"
    "titan-sandboxd"
    "titan-aur-build"
    "titan-aur-scan"
    "titan-exec-hook"
    "titan-cpu-bench"
    "titan-hwm"
    "titan-hwm-daemon"
    "titan-bugreport"
)

for bin in "${BINARIES[@]}"; do
    src="$REPO_DIR/airootfs/usr/local/bin/$bin"
    # THM binaries are built locally from the private submodule (never committed to airootfs/)
    case "$bin" in
        titan-hwm-daemon|titan-hwm)
            if [ -f "$REPO_DIR/titan-hwm-v3/build/$bin" ]; then
                src="$REPO_DIR/titan-hwm-v3/build/$bin"
            fi
            ;;
        titan-cpu-bench)
            if [ -f "$REPO_DIR/titan-hwm-v3/build/bench_cpu_headroom" ]; then
                src="$REPO_DIR/titan-hwm-v3/build/bench_cpu_headroom"
            fi
            ;;
    esac
    dest="$PEN_ROOT/usr/local/bin/$bin"
    if [ -f "$src" ]; then
        echo "  -> Copying $bin"
        was_immutable=0
        if [ -e "$dest" ]; then
            if lsattr "$dest" 2>/dev/null | grep -q -- "-i-"; then
                was_immutable=1
                sudo chattr -i "$dest"
            fi
        fi
        sudo cp -f "$src" "$dest"
        sudo chmod 755 "$dest"
        if [ "$was_immutable" -eq 1 ]; then
            sudo chattr +i "$dest"
        fi
        # Also sync to /usr/bin on target
        if [ -d "$PEN_ROOT/usr/bin" ]; then
            sudo cp -f "$src" "$PEN_ROOT/usr/bin/$bin"
            sudo chmod 755 "$PEN_ROOT/usr/bin/$bin"
        fi
    else
        echo "  [!] Warning: $src not found, skipping"
    fi
done

echo ""
echo "[*] Super+M  -> Host Quickshell media controls"
echo "[*] Super+Tab -> Host Quickshell overview (Image 2)"

echo ""
echo "[1b/3] Installing QML modules (TitanUI / optional Quickshell runtime)..."
if [ -d "$REPO_DIR/airootfs/usr/lib/qt6/qml/Quickshell" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/lib/qt6/qml"
    sudo cp -rP "$REPO_DIR/airootfs/usr/lib/qt6/qml/Quickshell" "$PEN_ROOT/usr/lib/qt6/qml/"
    echo "  -> Installed Quickshell QML modules (legacy/optional)"
fi
# Native media HUD / workspace overview import ArchTitan.TitanUI at runtime.
if [ -d "$REPO_DIR/airootfs/usr/lib/qt6/qml/ArchTitan" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/lib/qt6/qml"
    sudo cp -rP "$REPO_DIR/airootfs/usr/lib/qt6/qml/ArchTitan" "$PEN_ROOT/usr/lib/qt6/qml/"
    echo "  -> Installed ArchTitan TitanUI QML modules"
fi
# Quickshell's AI chat imports org.kde.syntaxhighlighting. Without this module
# the whole shell config fails to load, so no global shortcuts or IPC handlers.
if [ -d "$REPO_DIR/airootfs/usr/lib/qt6/qml/org/kde/syntaxhighlighting" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/lib/qt6/qml/org/kde"
    sudo cp -a "$REPO_DIR/airootfs/usr/lib/qt6/qml/org/kde/syntaxhighlighting" "$PEN_ROOT/usr/lib/qt6/qml/org/kde/"
    echo "  -> Installed org.kde.syntaxhighlighting QML module"
fi
if [ -d "$REPO_DIR/airootfs/usr/share/org.kde.syntax-highlighting" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/org.kde.syntax-highlighting"
    sudo cp -a "$REPO_DIR/airootfs/usr/share/org.kde.syntax-highlighting/." "$PEN_ROOT/usr/share/org.kde.syntax-highlighting/"
    echo "  -> Installed syntax-highlighting definitions"
fi
if ls "$REPO_DIR/airootfs/usr/lib/libjemalloc.so"* 1>/dev/null 2>&1; then
    sudo cp -P "$REPO_DIR/airootfs/usr/lib/libjemalloc.so"* "$PEN_ROOT/usr/lib/" 2>/dev/null || true
fi
if ls "$REPO_DIR/airootfs/usr/lib/libcpptrace.so"* 1>/dev/null 2>&1; then
    sudo cp -P "$REPO_DIR/airootfs/usr/lib/libcpptrace.so"* "$PEN_ROOT/usr/lib/" 2>/dev/null || true
fi
if ls "$REPO_DIR/airootfs/usr/lib/libdwarf.so"* 1>/dev/null 2>&1; then
    sudo cp -P "$REPO_DIR/airootfs/usr/lib/libdwarf"* "$PEN_ROOT/usr/lib/" 2>/dev/null || true
    echo "  -> Installed libdwarf for quickshell"
fi
# Required by the org.kde.syntaxhighlighting QML plugin imported by Quickshell.
if [ -e "$REPO_DIR/airootfs/usr/lib/libKF6SyntaxHighlighting.so.6" ]; then
    sudo cp -a "$REPO_DIR/airootfs/usr/lib/libKF6SyntaxHighlighting.so"* "$PEN_ROOT/usr/lib/" 2>/dev/null || true
    echo "  -> Installed libKF6SyntaxHighlighting for quickshell"
fi
if [ -d "$REPO_DIR/airootfs/usr/share/fonts/TTF/illogical-impulse-google-sans-flex" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/fonts/TTF"
    sudo cp -r "$REPO_DIR/airootfs/usr/share/fonts/TTF/illogical-impulse-google-sans-flex" "$PEN_ROOT/usr/share/fonts/TTF/"
fi

echo ""
echo "[1c/3] Syncing Hyprland config (native titan-shell, no quickshell)..."
sudo mkdir -p "$PEN_ROOT/etc/skel/.config/hypr"
sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.conf" "$PEN_ROOT/etc/skel/.config/hypr/hyprland.conf"
sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.lua"  "$PEN_ROOT/etc/skel/.config/hypr/hyprland.lua"
for home in "$PEN_ROOT/home/archtitan" "$PEN_ROOT/home/"*; do
  if [ -f "$home/.config/hypr/hyprland.conf" ]; then
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.conf" "$home/.config/hypr/hyprland.conf"
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.lua"  "$home/.config/hypr/hyprland.lua"
    echo "  -> Updated $home hypr config"
  fi
done

echo ""
echo "[2/3] Installing systemd user services to $PEN_ROOT/etc/systemd/user/..."
sudo mkdir -p "$PEN_ROOT/etc/systemd/user"
sudo cp -f "$REPO_DIR/airootfs/etc/systemd/user/titan-adaptive-wallpaper.service" "$PEN_ROOT/etc/systemd/user/"
sudo chmod 644 "$PEN_ROOT/etc/systemd/user/titan-adaptive-wallpaper.service"

# Sync private THM default config when submodule is present
if [ -f "$REPO_DIR/titan-hwm-v3/config/titan-hwm.conf" ]; then
    sudo install -Dm644 "$REPO_DIR/titan-hwm-v3/config/titan-hwm.conf" "$PEN_ROOT/etc/titan-hwm/config"
    echo "  -> Synced THM config to /etc/titan-hwm/config"
fi

# Sync Titan Sandbox hardened policies
if [ -d "$REPO_DIR/airootfs/etc/titan-sandbox/policies" ]; then
    sudo mkdir -p "$PEN_ROOT/etc/titan-sandbox/policies"
    sudo cp -f "$REPO_DIR/airootfs/etc/titan-sandbox/policies/"*.toml "$PEN_ROOT/etc/titan-sandbox/policies/"
    echo "  -> Synced Titan Sandbox policies to /etc/titan-sandbox/policies/"
fi

# Sync power polkit rule & enable power-profiles-daemon.service at boot
if [ -f "$REPO_DIR/airootfs/usr/share/polkit-1/rules.d/50-archtitan-power.rules" ]; then
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/polkit-1/rules.d/50-archtitan-power.rules" \
        "$PEN_ROOT/usr/share/polkit-1/rules.d/50-archtitan-power.rules"
    echo "  -> Synced polkit power-profile rule"
fi
if [ -f "$PEN_ROOT/usr/lib/systemd/system/power-profiles-daemon.service" ]; then
    sudo mkdir -p "$PEN_ROOT/etc/systemd/system/graphical.target.wants"
    sudo ln -sfn /usr/lib/systemd/system/power-profiles-daemon.service \
        "$PEN_ROOT/etc/systemd/system/graphical.target.wants/power-profiles-daemon.service"
    echo "  -> Enabled power-profiles-daemon.service in graphical.target.wants"
fi

# Sync Titan Package Manager (titanpkg / tpac)
if [ -d "$REPO_DIR/airootfs/usr/local/lib/titanpkg/titanpkg" ]; then
    sudo mkdir -p \
        "$PEN_ROOT/usr/local/lib/titanpkg" \
        "$PEN_ROOT/etc/titanpkg/repos.d" \
        "$PEN_ROOT/var/lib/titanpkg" \
        "$PEN_ROOT/var/cache/titanpkg" \
        "$PEN_ROOT/usr/share/bash-completion/completions" \
        "$PEN_ROOT/usr/share/fish/vendor_completions.d" \
        "$PEN_ROOT/usr/share/zsh/site-functions" \
        "$PEN_ROOT/usr/local/share/man/man1"
    sudo rm -rf "$PEN_ROOT/usr/local/lib/titanpkg/titanpkg"
    sudo cp -R "$REPO_DIR/airootfs/usr/local/lib/titanpkg/titanpkg" "$PEN_ROOT/usr/local/lib/titanpkg/"
    sudo install -m 0755 "$REPO_DIR/airootfs/usr/local/bin/titanpkg" "$PEN_ROOT/usr/local/bin/titanpkg"
    sudo ln -sfn titanpkg "$PEN_ROOT/usr/local/bin/tpac"
    sudo install -m 0755 "$REPO_DIR/airootfs/usr/local/bin/tpac-tui" "$PEN_ROOT/usr/local/bin/tpac-tui"
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/applications/titanpkg-tui.desktop" \
        "$PEN_ROOT/usr/share/applications/titanpkg-tui.desktop"
    # Preserve user edits to /etc/titanpkg configs if already present
    [ -f "$PEN_ROOT/etc/titanpkg/titanpkg.json" ] || \
        sudo install -m 0644 "$REPO_DIR/airootfs/etc/titanpkg/titanpkg.json" "$PEN_ROOT/etc/titanpkg/titanpkg.json"
    [ -f "$PEN_ROOT/etc/titanpkg/repos.d/archtitan.json" ] || \
        sudo install -m 0644 "$REPO_DIR/airootfs/etc/titanpkg/repos.d/archtitan.json" "$PEN_ROOT/etc/titanpkg/repos.d/archtitan.json"
    sudo install -m 0644 "$REPO_DIR/airootfs/usr/share/bash-completion/completions/titanpkg" \
        "$PEN_ROOT/usr/share/bash-completion/completions/titanpkg"
    sudo ln -sfn titanpkg "$PEN_ROOT/usr/share/bash-completion/completions/tpac"
    sudo install -m 0644 "$REPO_DIR/airootfs/usr/share/fish/vendor_completions.d/titanpkg.fish" \
        "$PEN_ROOT/usr/share/fish/vendor_completions.d/titanpkg.fish"
    sudo ln -sfn titanpkg.fish "$PEN_ROOT/usr/share/fish/vendor_completions.d/tpac.fish"
    sudo install -m 0644 "$REPO_DIR/airootfs/usr/share/zsh/site-functions/_titanpkg" \
        "$PEN_ROOT/usr/share/zsh/site-functions/_titanpkg"
    sudo install -m 0644 "$REPO_DIR/airootfs/usr/local/share/man/man1/titanpkg.1" \
        "$PEN_ROOT/usr/local/share/man/man1/titanpkg.1"
    sudo ln -sfn titanpkg.1 "$PEN_ROOT/usr/local/share/man/man1/tpac.1"
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/lib/tmpfiles.d/titanpkg.conf" \
        "$PEN_ROOT/usr/lib/tmpfiles.d/titanpkg.conf"
    echo "  -> Synced titanpkg / tpac runtime, configs, completions & manpage"
fi

# Sync updated Plymouth boot logos
if [ -f "$REPO_DIR/airootfs/usr/share/plymouth/themes/archtitan-rise/assets/logo.png" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/plymouth/themes/archtitan-rise/assets"
    sudo cp -f "$REPO_DIR/airootfs/usr/share/plymouth/themes/archtitan-rise/assets/logo.png" "$PEN_ROOT/usr/share/plymouth/themes/archtitan-rise/assets/logo.png"
    echo "  -> Synced archtitan-rise Plymouth logo"
fi
if [ -f "$REPO_DIR/airootfs/usr/share/plymouth/themes/archtitan/logo.png" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/plymouth/themes/archtitan"
    sudo cp -f "$REPO_DIR/airootfs/usr/share/plymouth/themes/archtitan/logo.png" "$PEN_ROOT/usr/share/plymouth/themes/archtitan/logo.png"
    echo "  -> Synced archtitan Plymouth logo"
fi

echo ""
echo "[3/3] Configuring user environment for archtitan..."
TARGET_USER_HOME="$PEN_ROOT/home/archtitan"
if [ -d "$TARGET_USER_HOME" ]; then
    # Ensure config & user systemd dirs exist
    mkdir -p "$TARGET_USER_HOME/.config/archtitan"
    mkdir -p "$TARGET_USER_HOME/.config/systemd/user/default.target.wants"

    # Copy service to user config directory and enable it
    cp -f "$REPO_DIR/airootfs/etc/systemd/user/titan-adaptive-wallpaper.service" "$TARGET_USER_HOME/.config/systemd/user/"
    ln -sf "../titan-adaptive-wallpaper.service" "$TARGET_USER_HOME/.config/systemd/user/default.target.wants/titan-adaptive-wallpaper.service"

    # Setup initial adaptive-wallpaper.json if not present
    if [ ! -f "$TARGET_USER_HOME/.config/archtitan/adaptive-wallpaper.json" ]; then
        ACTIVE_WP=$(cat "$TARGET_USER_HOME/.config/archtitan/wallpaper" 2>/dev/null | head -n 1 || echo "")
        if [ -z "$ACTIVE_WP" ] || [ ! -f "$ACTIVE_WP" ] || [[ "$ACTIVE_WP" == *"/archtitan/wallpapers/"* ]]; then
            ACTIVE_WP="/usr/share/backgrounds/archtitan/wallpaper.png"
        fi
        cat <<EOF > "$TARGET_USER_HOME/.config/archtitan/adaptive-wallpaper.json"
{
  "enabled": true,
  "autoSync": true,
  "intensity": 0.7,
  "originalWallpaper": "${ACTIVE_WP}",
  "manualPaletteOverride": ""
}
EOF
    fi

    # Sync Hyprland & Waybar configs if present
    if [ -d "$TARGET_USER_HOME/.config/hypr" ]; then
        sudo cp -f "$REPO_DIR/airootfs/home/archtitan/.config/hypr/hyprland.conf" "$TARGET_USER_HOME/.config/hypr/" 2>/dev/null || true
        sudo cp -f "$REPO_DIR/airootfs/home/archtitan/.config/hypr/hyprland.lua" "$TARGET_USER_HOME/.config/hypr/" 2>/dev/null || true
    fi
    if [ -d "$REPO_DIR/airootfs/home/archtitan/.config/waybar" ]; then
        sudo mkdir -p "$TARGET_USER_HOME/.config/waybar"
        sudo cp -f "$REPO_DIR/airootfs/home/archtitan/.config/waybar/"* "$TARGET_USER_HOME/.config/waybar/" 2>/dev/null || true
        echo "  -> Synced Waybar config & music-aurora CSS to user"
    fi
    if [ -f "$REPO_DIR/airootfs/home/archtitan/.config/fish/config.fish" ]; then
        sudo mkdir -p "$TARGET_USER_HOME/.config/fish"
        sudo cp -f "$REPO_DIR/airootfs/home/archtitan/.config/fish/config.fish" "$TARGET_USER_HOME/.config/fish/config.fish" 2>/dev/null || true
    fi
    if [ -f "$REPO_DIR/airootfs/home/archtitan/.config/kitty/kitty.conf" ]; then
        sudo mkdir -p "$TARGET_USER_HOME/.config/kitty"
        sudo cp -f "$REPO_DIR/airootfs/home/archtitan/.config/kitty/kitty.conf" "$TARGET_USER_HOME/.config/kitty/kitty.conf" 2>/dev/null || true
    fi
    if [ -f "$REPO_DIR/airootfs/home/archtitan/.bashrc" ]; then
        sudo cp -f "$REPO_DIR/airootfs/home/archtitan/.bashrc" "$TARGET_USER_HOME/.bashrc" 2>/dev/null || true
    fi

    # Sync Quickshell and Illogical Impulse configs
    if [ -d "$REPO_DIR/airootfs/home/archtitan/.config/quickshell" ]; then
        sudo mkdir -p "$TARGET_USER_HOME/.config/quickshell"
        sudo cp -rP "$REPO_DIR/airootfs/home/archtitan/.config/quickshell/"* "$TARGET_USER_HOME/.config/quickshell/" 2>/dev/null || true
        echo "  -> Synced quickshell config to user"
    fi
    if [ -d "$REPO_DIR/airootfs/home/archtitan/.config/illogical-impulse" ]; then
        sudo mkdir -p "$TARGET_USER_HOME/.config/illogical-impulse"
        sudo cp -rP "$REPO_DIR/airootfs/home/archtitan/.config/illogical-impulse/"* "$TARGET_USER_HOME/.config/illogical-impulse/" 2>/dev/null || true
        echo "  -> Synced illogical-impulse config to user"
    fi

    # Fix ownership to 1000:1000
    sudo chown -R 1000:1000 "$TARGET_USER_HOME/.config" 2>/dev/null || true
    echo "  -> User config and systemd auto-start configured."
fi

# Sync /etc/skel configs
if [ -d "$PEN_ROOT/etc/skel" ]; then
    sudo mkdir -p "$PEN_ROOT/etc/skel/.config/hypr" "$PEN_ROOT/etc/skel/.config/waybar" "$PEN_ROOT/etc/skel/.config/quickshell" "$PEN_ROOT/etc/skel/.config/illogical-impulse"
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.conf" "$PEN_ROOT/etc/skel/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.lua" "$PEN_ROOT/etc/skel/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/waybar/"* "$PEN_ROOT/etc/skel/.config/waybar/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/etc/skel/.config/quickshell/"* "$PEN_ROOT/etc/skel/.config/quickshell/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/etc/skel/.config/illogical-impulse/"* "$PEN_ROOT/etc/skel/.config/illogical-impulse/" 2>/dev/null || true
fi

# Sync /root configs if present
if [ -d "$PEN_ROOT/root" ]; then
    sudo mkdir -p "$PEN_ROOT/root/.config/hypr" "$PEN_ROOT/root/.config/waybar" "$PEN_ROOT/root/.config/quickshell" "$PEN_ROOT/root/.config/illogical-impulse"
    sudo cp -f "$REPO_DIR/airootfs/root/.config/hypr/hyprland.conf" "$PEN_ROOT/root/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/hypr/hyprland.lua" "$PEN_ROOT/root/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/waybar/"* "$PEN_ROOT/root/.config/waybar/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/root/.config/quickshell/"* "$PEN_ROOT/root/.config/quickshell/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/root/.config/illogical-impulse/"* "$PEN_ROOT/root/.config/illogical-impulse/" 2>/dev/null || true
fi

echo ""
echo "[*] Flushing filesystem buffers to disk..."
sync

echo ""
echo "═══════════════════════════════════════════════════════════════"
echo "  [✓] All recent ArchTitan modifications synced successfully!"
echo "═══════════════════════════════════════════════════════════════"

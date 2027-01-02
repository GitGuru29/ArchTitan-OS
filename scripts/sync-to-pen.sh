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
    "titan-sysmon"
    "titan-qs-start"
    "titan-bar-daemon"
    "titan-git-hud"
    "titan-browser"
    "titan-browser-launch"
    "lethe"
    "titan-cycle-power"
    "titan-workspace-hud"
    "titan-adaptive-wallpaper"
    "archtitan-settings"
    "titan-set-wallpaper"
    "titan-wallpaper-restore"
    "titan-wallpaper-picker"
    "titan-media-hud"
    "titan-powermenu"
    "titan-focus"
    "titan-hotzones"
    "titan-zone-osd"
    "titan-theme"
    "titan-waybar-theme"
    "titan-cava"
    "titan-audio-monitor"
    "titan-screenshot"
    "titan-recorder"
    "titan-notifications"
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
    "titan-hwm-waybar"
    "titan-thm-first-run"
    "titan-bugreport"
    "titan-drivers"
    "archtitan-postinstall"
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
        if [ -L "$dest" ]; then
            sudo rm -f "$dest"
        fi
        sudo cp -f "$src" "$dest"
        sudo chmod 755 "$dest"
        if [ "$was_immutable" -eq 1 ]; then
            sudo chattr +i "$dest"
        fi
        # Also sync to /usr/bin on target
        if [ -d "$PEN_ROOT/usr/bin" ]; then
            if [ -L "$PEN_ROOT/usr/bin/$bin" ]; then
                sudo rm -f "$PEN_ROOT/usr/bin/$bin"
            fi
            sudo cp -f "$src" "$PEN_ROOT/usr/bin/$bin"
            sudo chmod 755 "$PEN_ROOT/usr/bin/$bin"
        fi
    else
        echo "  [!] Warning: $src not found, skipping"
    fi
done

# Remove legacy custom /usr/local/bin/waybar binary (built against libgps.so.32 / libsndio.so.7)
# so PATH uses system /usr/bin/waybar (0.16.0+), which includes workspace-taskbar max-icons support.
if [ -e "$PEN_ROOT/usr/local/bin/waybar" ] && [ ! -f "$REPO_DIR/airootfs/usr/local/bin/waybar" ]; then
    if lsattr "$PEN_ROOT/usr/local/bin/waybar" 2>/dev/null | grep -q -- "-i-"; then
        sudo chattr -i "$PEN_ROOT/usr/local/bin/waybar"
    fi
    sudo rm -f "$PEN_ROOT/usr/local/bin/waybar"
    echo "  -> Removed stale /usr/local/bin/waybar (using system /usr/bin/waybar)"
fi
if [ ! -x "$PEN_ROOT/usr/bin/waybar" ]; then
    echo "  [!] Warning: $PEN_ROOT/usr/bin/waybar not found — install official waybar package on target!"
fi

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
# Native media HUD / workspace overview / Control Center / Settings import ArchTitan.TitanUI at runtime.
if [ -f "$REPO_DIR/airootfs/usr/lib/libTitanUI.so" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/lib"
    sudo cp -f "$REPO_DIR/airootfs/usr/lib/libTitanUI.so" "$PEN_ROOT/usr/lib/libTitanUI.so"
    echo "  -> Installed libTitanUI.so (TDL 3.0 C++ ThemeBackend)"
fi
if [ -d "$REPO_DIR/airootfs/usr/lib/qt6/qml/ArchTitan" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/lib/qt6/qml"
    sudo rm -rf "$PEN_ROOT/usr/lib/qt6/qml/ArchTitan"
    sudo cp -rP "$REPO_DIR/airootfs/usr/lib/qt6/qml/ArchTitan" "$PEN_ROOT/usr/lib/qt6/qml/"
    echo "  -> Installed ArchTitan.TitanUI QML module (TDL 3.0)"
fi
if [ -f "$REPO_DIR/airootfs/usr/include/archtitan/TitanPalette.h" ]; then
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/include/archtitan/TitanPalette.h" \
        "$PEN_ROOT/usr/include/archtitan/TitanPalette.h"
    echo "  -> Installed TitanPalette.h"
fi
# Sync TDL 3.0 themes & Qt5/Qt6 color schemes
if [ -d "$REPO_DIR/airootfs/usr/share/archtitan/themes" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/archtitan/themes"
    sudo cp -f "$REPO_DIR/airootfs/usr/share/archtitan/themes/"*.json "$PEN_ROOT/usr/share/archtitan/themes/"
    echo "  -> Synced ArchTitan theme presets (TDL 3.0 Obsidian-Indigo Signature)"
fi
for wp_dir in "usr/local/share/titan/wallpaper-picker-ui" "usr/share/titan/wallpaper-picker-ui"; do
    if [ -d "$REPO_DIR/airootfs/$wp_dir/qml" ]; then
        sudo mkdir -p "$PEN_ROOT/$wp_dir/qml"
        sudo cp -f "$REPO_DIR/airootfs/$wp_dir/qml/"* "$PEN_ROOT/$wp_dir/qml/"
        echo "  -> Synced $wp_dir QML UI"
    fi
done
for qtver in qt5ct qt6ct; do
    if [ -d "$REPO_DIR/airootfs/usr/share/$qtver/colors" ]; then
        sudo mkdir -p "$PEN_ROOT/usr/share/$qtver/colors"
        sudo cp -f "$REPO_DIR/airootfs/usr/share/$qtver/colors/"*.conf "$PEN_ROOT/usr/share/$qtver/colors/"
        echo "  -> Synced $qtver color schemes"
    fi
done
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

# Sync power & driver polkit rules and enable power-profiles-daemon.service at boot
if [ -f "$REPO_DIR/airootfs/usr/share/polkit-1/rules.d/50-archtitan-power.rules" ]; then
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/polkit-1/rules.d/50-archtitan-power.rules" \
        "$PEN_ROOT/usr/share/polkit-1/rules.d/50-archtitan-power.rules"
    echo "  -> Synced polkit power-profile rule"
fi
if [ -f "$REPO_DIR/airootfs/usr/share/polkit-1/actions/org.archtitan.drivers.policy" ]; then
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/polkit-1/actions/org.archtitan.drivers.policy" \
        "$PEN_ROOT/usr/share/polkit-1/actions/org.archtitan.drivers.policy"
fi
if [ -f "$REPO_DIR/airootfs/usr/share/polkit-1/rules.d/50-archtitan-drivers.rules" ]; then
    sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/polkit-1/rules.d/50-archtitan-drivers.rules" \
        "$PEN_ROOT/usr/share/polkit-1/rules.d/50-archtitan-drivers.rules"
    echo "  -> Synced polkit titan-drivers policy & rule"
fi
if [ -f "$PEN_ROOT/usr/lib/systemd/system/power-profiles-daemon.service" ]; then
    sudo mkdir -p "$PEN_ROOT/etc/systemd/system/graphical.target.wants"
    sudo ln -sfn /usr/lib/systemd/system/power-profiles-daemon.service \
        "$PEN_ROOT/etc/systemd/system/graphical.target.wants/power-profiles-daemon.service"
    echo "  -> Enabled power-profiles-daemon.service in graphical.target.wants"
fi
if [ -L "$PEN_ROOT/etc/systemd/system/multi-user.target.wants/haveged.service" ]; then
    sudo rm -f "$PEN_ROOT/etc/systemd/system/multi-user.target.wants/haveged.service"
    echo "  -> Disabled haveged.service (Linux 6.x uses native kernel CRNG)"
fi

# Sync Titan Package Manager (native C++20 titanpkg / tpac / tpac-tui)
if [ -x "$REPO_DIR/airootfs/usr/local/bin/titanpkg" ] || [ -d "$REPO_DIR/airootfs/usr/local/lib/titanpkg/titanpkg" ]; then
    sudo mkdir -p \
        "$PEN_ROOT/etc/titanpkg/repos.d" \
        "$PEN_ROOT/var/lib/titanpkg" \
        "$PEN_ROOT/var/cache/titanpkg" \
        "$PEN_ROOT/usr/share/bash-completion/completions" \
        "$PEN_ROOT/usr/share/fish/vendor_completions.d" \
        "$PEN_ROOT/usr/share/zsh/site-functions" \
        "$PEN_ROOT/usr/local/share/man/man1"
    if [ -d "$REPO_DIR/airootfs/usr/local/lib/titanpkg/titanpkg" ]; then
        sudo mkdir -p "$PEN_ROOT/usr/local/lib/titanpkg"
        sudo rm -rf "$PEN_ROOT/usr/local/lib/titanpkg/titanpkg"
        sudo cp -R "$REPO_DIR/airootfs/usr/local/lib/titanpkg/titanpkg" "$PEN_ROOT/usr/local/lib/titanpkg/"
    else
        # Remove obsolete Python titanpkg runtime when native C++20 binary is staged
        sudo rm -rf "$PEN_ROOT/usr/local/lib/titanpkg"
    fi
    sudo install -m 0755 "$REPO_DIR/airootfs/usr/local/bin/titanpkg" "$PEN_ROOT/usr/local/bin/titanpkg"
    sudo ln -sfn titanpkg "$PEN_ROOT/usr/local/bin/tpac"
    [ -x "$REPO_DIR/airootfs/usr/local/bin/tpac-tui" ] && \
        sudo install -m 0755 "$REPO_DIR/airootfs/usr/local/bin/tpac-tui" "$PEN_ROOT/usr/local/bin/tpac-tui"
    [ -f "$REPO_DIR/airootfs/usr/share/applications/titanpkg-tui.desktop" ] && \
        sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/applications/titanpkg-tui.desktop" \
            "$PEN_ROOT/usr/share/applications/titanpkg-tui.desktop"
    # Preserve user edits to /etc/titanpkg configs if already present, while migrating
    # legacy siglevel="required" when no trusted.gpg keyring is provisioned yet.
    for tcfg in "etc/titanpkg/titanpkg.json" "etc/titanpkg/repos.d/archtitan.json"; do
        if [ ! -f "$PEN_ROOT/$tcfg" ]; then
            sudo install -m 0644 "$REPO_DIR/airootfs/$tcfg" "$PEN_ROOT/$tcfg"
        elif [ ! -s "$PEN_ROOT/etc/titanpkg/trusted.gpg" ] && grep -q '"siglevel"[[:space:]]*:[[:space:]]*"required"' "$PEN_ROOT/$tcfg" 2>/dev/null; then
            sudo sed -i 's/"siglevel"[[:space:]]*:[[:space:]]*"required"/"siglevel": "optional"/' "$PEN_ROOT/$tcfg"
        fi
    done
    [ -f "$REPO_DIR/airootfs/usr/share/bash-completion/completions/titanpkg" ] && {
        sudo install -m 0644 "$REPO_DIR/airootfs/usr/share/bash-completion/completions/titanpkg" \
            "$PEN_ROOT/usr/share/bash-completion/completions/titanpkg"
        sudo ln -sfn titanpkg "$PEN_ROOT/usr/share/bash-completion/completions/tpac"
    }
    [ -f "$REPO_DIR/airootfs/usr/share/fish/vendor_completions.d/titanpkg.fish" ] && {
        sudo install -m 0644 "$REPO_DIR/airootfs/usr/share/fish/vendor_completions.d/titanpkg.fish" \
            "$PEN_ROOT/usr/share/fish/vendor_completions.d/titanpkg.fish"
        sudo ln -sfn titanpkg.fish "$PEN_ROOT/usr/share/fish/vendor_completions.d/tpac.fish"
    }
    [ -f "$REPO_DIR/airootfs/usr/share/zsh/site-functions/_titanpkg" ] && \
        sudo install -m 0644 "$REPO_DIR/airootfs/usr/share/zsh/site-functions/_titanpkg" \
            "$PEN_ROOT/usr/share/zsh/site-functions/_titanpkg"
    [ -f "$REPO_DIR/airootfs/usr/local/share/man/man1/titanpkg.1" ] && {
        sudo install -m 0644 "$REPO_DIR/airootfs/usr/local/share/man/man1/titanpkg.1" \
            "$PEN_ROOT/usr/local/share/man/man1/titanpkg.1"
        sudo ln -sfn titanpkg.1 "$PEN_ROOT/usr/local/share/man/man1/tpac.1"
    }
    [ -f "$REPO_DIR/airootfs/usr/lib/tmpfiles.d/titanpkg.conf" ] && \
        sudo install -Dm644 "$REPO_DIR/airootfs/usr/lib/tmpfiles.d/titanpkg.conf" \
            "$PEN_ROOT/usr/lib/tmpfiles.d/titanpkg.conf"
    echo "  -> Synced titanpkg / tpac runtime, configs, completions & manpage"
fi

# Sync Titan Browser desktop entry, icon, compatibility alias & /etc/environment
if [ -f "$REPO_DIR/airootfs/usr/local/bin/titan-browser" ]; then
    sudo ln -sfn titan-browser "$PEN_ROOT/usr/local/bin/titanbrowser"
    # Remove legacy QtWebEngine browser artifacts that caused duplicate/broken entries in Spotlight
    sudo rm -f \
        "$PEN_ROOT/usr/share/applications/titanbrowser.desktop" \
        "$PEN_ROOT/usr/share/icons/hicolor/scalable/apps/titanbrowser.svg" \
        "$PEN_ROOT/usr/share/pixmaps/titanbrowser.svg" \
        "$PEN_ROOT/usr/bin/titanbrowser"
    [ -f "$REPO_DIR/airootfs/usr/share/applications/titan-browser.desktop" ] && \
        sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/applications/titan-browser.desktop" \
            "$PEN_ROOT/usr/share/applications/titan-browser.desktop"
    [ -f "$REPO_DIR/airootfs/usr/share/icons/hicolor/scalable/apps/titan-browser.svg" ] && \
        sudo install -Dm644 "$REPO_DIR/airootfs/usr/share/icons/hicolor/scalable/apps/titan-browser.svg" \
            "$PEN_ROOT/usr/share/icons/hicolor/scalable/apps/titan-browser.svg"
    [ -f "$REPO_DIR/airootfs/etc/lethe/lethe.toml" ] && \
        sudo install -Dm644 "$REPO_DIR/airootfs/etc/lethe/lethe.toml" "$PEN_ROOT/etc/lethe/lethe.toml"
    [ -f "$REPO_DIR/airootfs/etc/environment" ] && \
        sudo install -Dm644 "$REPO_DIR/airootfs/etc/environment" "$PEN_ROOT/etc/environment"
    echo "  -> Synced Titan Browser desktop entry, icon, /etc/lethe/lethe.toml, titanbrowser alias & /etc/environment (cleaned legacy titanbrowser.desktop)"
    if [ ! -x "$PEN_ROOT/usr/local/bin/lethe" ] && [ ! -x "$PEN_ROOT/usr/bin/lethe" ]; then
        echo "  [!] Note: lethe metasearch binary is not installed on $PEN_ROOT (Titan Browser falls back to DuckDuckGo)."
        echo "      Build with: sudo pacman -S --needed rust && ./scripts/build-staged.sh"
    fi
    if [ -f "$PEN_ROOT/usr/share/applications/netsurf.desktop" ]; then
        echo "  [!] Note: netsurf is still installed on $PEN_ROOT (shows a 2nd browser in Spotlight)."
        echo "      Remove from host: sudo pacman --root $PEN_ROOT -Rns netsurf"
    fi
    titan_browser_missing=""
    if [ ! -e "$PEN_ROOT/usr/lib/libwebkit2gtk-4.1.so.0" ]; then
        titan_browser_missing="libwebkit2gtk-4.1.so.0 missing"
    elif [ -x "$PEN_ROOT/lib64/ld-linux-x86-64.so.2" ]; then
        if ! ld_out="$(LD_LIBRARY_PATH="$PEN_ROOT/usr/lib:$PEN_ROOT/lib" "$PEN_ROOT/lib64/ld-linux-x86-64.so.2" --list "$PEN_ROOT/usr/local/bin/titan-browser" 2>&1)" || echo "$ld_out" | grep -q "not found"; then
            titan_browser_missing="$(echo "$ld_out" | grep -E "not found|cannot open shared object" | tr '\n' '; ' || true)"
        fi
    fi
    if [ -n "$titan_browser_missing" ]; then
        echo "  [!] Note: Titan Browser runtime dependencies on $PEN_ROOT are incomplete ($titan_browser_missing)!"
        echo "      From host (full sync+upgrade so deps like libjxl/harfbuzz stay in sync):"
        echo "        sudo pacman --root $PEN_ROOT --cachedir $PEN_ROOT/var/cache/pacman/pkg --cachedir /var/cache/pacman/pkg --disable-sandbox -Syu webkit2gtk-4.1"
        echo "      Or after booting ArchTitan OS: sudo pacman -Syu webkit2gtk-4.1"
    fi
fi

# Sync updated SDDM & GRUB TDL 3.0 themes
if [ -d "$REPO_DIR/airootfs/usr/share/sddm/themes/archtitan" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/sddm/themes/archtitan"
    sudo cp -r "$REPO_DIR/airootfs/usr/share/sddm/themes/archtitan/." "$PEN_ROOT/usr/share/sddm/themes/archtitan/"
    echo "  -> Synced SDDM TDL 3.0 theme"
fi
if [ -f "$REPO_DIR/airootfs/usr/share/grub/themes/archtitan/theme.txt" ]; then
    sudo mkdir -p "$PEN_ROOT/usr/share/grub/themes/archtitan"
    sudo cp -f "$REPO_DIR/airootfs/usr/share/grub/themes/archtitan/theme.txt" "$PEN_ROOT/usr/share/grub/themes/archtitan/theme.txt"
    echo "  -> Synced GRUB TDL 3.0 theme.txt"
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

# Sync Xorg drop-ins (e.g., hybrid-GPU ScreenInit crash workaround for SDDM)
if [ -d "$REPO_DIR/airootfs/etc/X11/xorg.conf.d" ]; then
    sudo mkdir -p "$PEN_ROOT/etc/X11/xorg.conf.d"
    for conf in "$REPO_DIR/airootfs/etc/X11/xorg.conf.d/"*.conf; do
        [ -f "$conf" ] || continue
        sudo install -m 0644 "$conf" "$PEN_ROOT/etc/X11/xorg.conf.d/$(basename "$conf")"
    done
    echo "  -> Synced X11 xorg.conf.d drop-ins"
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

    # Sync TDL 3.0 theme, GTK3/GTK4 CSS, Qt5/Qt6 configs, SwayNC/SwayOSD/Hyprlock/Kitty
    sync_tdl_user_configs() {
        local src_cfg="$1"
        local dst_cfg="$2"
        sudo mkdir -p \
            "$dst_cfg/archtitan" \
            "$dst_cfg/gtk-3.0" \
            "$dst_cfg/gtk-4.0" \
            "$dst_cfg/qt5ct" \
            "$dst_cfg/qt6ct" \
            "$dst_cfg/swaync" \
            "$dst_cfg/swayosd" \
            "$dst_cfg/hypr" \
            "$dst_cfg/kitty"
        sudo cp -f "$src_cfg/archtitan/theme.json"      "$dst_cfg/archtitan/theme.json"      2>/dev/null || true
        sudo cp -f "$src_cfg/gtk-3.0/settings.ini"      "$dst_cfg/gtk-3.0/settings.ini"      2>/dev/null || true
        sudo cp -f "$src_cfg/gtk-3.0/gtk.css"           "$dst_cfg/gtk-3.0/gtk.css"           2>/dev/null || true
        sudo cp -f "$src_cfg/gtk-4.0/settings.ini"      "$dst_cfg/gtk-4.0/settings.ini"      2>/dev/null || true
        sudo cp -f "$src_cfg/gtk-4.0/gtk.css"           "$dst_cfg/gtk-4.0/gtk.css"           2>/dev/null || true
        sudo cp -f "$src_cfg/qt5ct/qt5ct.conf"          "$dst_cfg/qt5ct/qt5ct.conf"          2>/dev/null || true
        sudo cp -f "$src_cfg/qt6ct/qt6ct.conf"          "$dst_cfg/qt6ct/qt6ct.conf"          2>/dev/null || true
        sudo cp -f "$src_cfg/swaync/config.json"        "$dst_cfg/swaync/config.json"        2>/dev/null || true
        sudo cp -f "$src_cfg/swaync/style.css"          "$dst_cfg/swaync/style.css"          2>/dev/null || true
        sudo cp -f "$src_cfg/swayosd/style.css"         "$dst_cfg/swayosd/style.css"         2>/dev/null || true
        sudo cp -f "$src_cfg/hypr/hyprlock.conf"        "$dst_cfg/hypr/hyprlock.conf"        2>/dev/null || true
        sudo cp -f "$src_cfg/kitty/current-theme.conf"  "$dst_cfg/kitty/current-theme.conf"  2>/dev/null || true
        sudo cp -f "$src_cfg/mimeapps.list"             "$dst_cfg/mimeapps.list"             2>/dev/null || true
    }

    sync_tdl_user_configs "$REPO_DIR/airootfs/home/archtitan/.config" "$TARGET_USER_HOME/.config"
    echo "  -> Synced TDL 3.0 theme.json, GTK3/GTK4 CSS, Qt5/Qt6 & overlay configs"

    # Also sync TDL 3.0 + Hyprland + Waybar configs to any other user home on the installed pen
    for other_home in "$PEN_ROOT/home/"*; do
        if [ -d "$other_home/.config" ] && [ "$other_home" != "$TARGET_USER_HOME" ]; then
            sync_tdl_user_configs "$REPO_DIR/airootfs/etc/skel/.config" "$other_home/.config"
            sudo mkdir -p "$other_home/.config/waybar"
            sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/waybar/"* "$other_home/.config/waybar/" 2>/dev/null || true
            uid_gid="$(stat -c '%u:%g' "$other_home")"
            if [ -f "$REPO_DIR/airootfs/etc/skel/.bashrc" ]; then
                sudo cp -f "$REPO_DIR/airootfs/etc/skel/.bashrc" "$other_home/.bashrc" 2>/dev/null || true
                sudo chown "$uid_gid" "$other_home/.bashrc" 2>/dev/null || true
            fi
            sudo chown -R "$uid_gid" "$other_home/.config" 2>/dev/null || true
            echo "  -> Synced TDL 3.0 configs to $other_home"
        fi
    done

    # Fix ownership to 1000:1000
    sudo chown -R 1000:1000 "$TARGET_USER_HOME/.config" 2>/dev/null || true
    echo "  -> User config and systemd auto-start configured."
fi

# Sync /etc/skel configs
if [ -d "$PEN_ROOT/etc/skel" ]; then
    sudo mkdir -p \
        "$PEN_ROOT/etc/skel/.config/archtitan" \
        "$PEN_ROOT/etc/skel/.config/gtk-3.0" \
        "$PEN_ROOT/etc/skel/.config/gtk-4.0" \
        "$PEN_ROOT/etc/skel/.config/qt5ct" \
        "$PEN_ROOT/etc/skel/.config/qt6ct" \
        "$PEN_ROOT/etc/skel/.config/swaync" \
        "$PEN_ROOT/etc/skel/.config/swayosd" \
        "$PEN_ROOT/etc/skel/.config/kitty" \
        "$PEN_ROOT/etc/skel/.config/hypr" \
        "$PEN_ROOT/etc/skel/.config/waybar" \
        "$PEN_ROOT/etc/skel/.config/quickshell" \
        "$PEN_ROOT/etc/skel/.config/illogical-impulse"
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/archtitan/theme.json" "$PEN_ROOT/etc/skel/.config/archtitan/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/gtk-3.0/"* "$PEN_ROOT/etc/skel/.config/gtk-3.0/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/gtk-4.0/"* "$PEN_ROOT/etc/skel/.config/gtk-4.0/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/qt5ct/qt5ct.conf" "$PEN_ROOT/etc/skel/.config/qt5ct/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/qt6ct/qt6ct.conf" "$PEN_ROOT/etc/skel/.config/qt6ct/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/swaync/config.json" "$PEN_ROOT/etc/skel/.config/swaync/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/swaync/style.css" "$PEN_ROOT/etc/skel/.config/swaync/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/swayosd/style.css" "$PEN_ROOT/etc/skel/.config/swayosd/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/kitty/current-theme.conf" "$PEN_ROOT/etc/skel/.config/kitty/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.conf" "$PEN_ROOT/etc/skel/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprland.lua" "$PEN_ROOT/etc/skel/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/hypr/hyprlock.conf" "$PEN_ROOT/etc/skel/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/mimeapps.list" "$PEN_ROOT/etc/skel/.config/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.bashrc" "$PEN_ROOT/etc/skel/.bashrc" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/etc/skel/.config/waybar/"* "$PEN_ROOT/etc/skel/.config/waybar/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/etc/skel/.config/quickshell/"* "$PEN_ROOT/etc/skel/.config/quickshell/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/etc/skel/.config/illogical-impulse/"* "$PEN_ROOT/etc/skel/.config/illogical-impulse/" 2>/dev/null || true
fi

# Sync /root configs if present
if [ -d "$PEN_ROOT/root" ]; then
    sudo mkdir -p "$PEN_ROOT/root/.config/archtitan" "$PEN_ROOT/root/.config/swaync" "$PEN_ROOT/root/.config/swayosd" "$PEN_ROOT/root/.config/kitty" "$PEN_ROOT/root/.config/hypr" "$PEN_ROOT/root/.config/waybar" "$PEN_ROOT/root/.config/quickshell" "$PEN_ROOT/root/.config/illogical-impulse"
    sudo cp -f "$REPO_DIR/airootfs/root/.bashrc" "$PEN_ROOT/root/.bashrc" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/archtitan/theme.json" "$PEN_ROOT/root/.config/archtitan/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/swaync/config.json" "$PEN_ROOT/root/.config/swaync/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/swaync/style.css" "$PEN_ROOT/root/.config/swaync/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/swayosd/style.css" "$PEN_ROOT/root/.config/swayosd/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/kitty/current-theme.conf" "$PEN_ROOT/root/.config/kitty/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/hypr/hyprland.conf" "$PEN_ROOT/root/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/hypr/hyprland.lua" "$PEN_ROOT/root/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/hypr/hyprlock.conf" "$PEN_ROOT/root/.config/hypr/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/mimeapps.list" "$PEN_ROOT/root/.config/" 2>/dev/null || true
    sudo cp -f "$REPO_DIR/airootfs/root/.config/waybar/"* "$PEN_ROOT/root/.config/waybar/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/root/.config/quickshell/"* "$PEN_ROOT/root/.config/quickshell/" 2>/dev/null || true
    sudo cp -rP "$REPO_DIR/airootfs/root/.config/illogical-impulse/"* "$PEN_ROOT/root/.config/illogical-impulse/" 2>/dev/null || true
fi

if [ -f "$PEN_ROOT/var/lib/pacman/db.lck" ]; then
    echo "  [!] Warning: $PEN_ROOT/var/lib/pacman/db.lck exists (interrupted pacman run)."
fi
if [ -f "$PEN_ROOT/etc/mkinitcpio.d/linux.preset" ]; then
    preset_kver="$(sed -n 's/^ALL_kver=["'\'']\?\([^"'\'']*\)["'\'']\?/\1/p' "$PEN_ROOT/etc/mkinitcpio.d/linux.preset" | head -n 1 || true)"
    if [ -n "$preset_kver" ] && [[ "$preset_kver" != /* ]] && [ ! -d "$PEN_ROOT/usr/lib/modules/$preset_kver" ]; then
        echo "  [!] Warning: $PEN_ROOT/etc/mkinitcpio.d/linux.preset hardcodes missing kernel '$preset_kver'."
        echo "      Set ALL_kver='/boot/vmlinuz-linux' and run 'arch-chroot $PEN_ROOT mkinitcpio -P' before rebooting!"
    fi
fi

echo ""
echo "[*] Flushing filesystem buffers to disk..."
sync

echo ""
echo "═══════════════════════════════════════════════════════════════"
echo "  [✓] All recent ArchTitan modifications synced successfully!"
echo "═══════════════════════════════════════════════════════════════"

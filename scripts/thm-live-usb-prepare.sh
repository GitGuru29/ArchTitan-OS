#!/usr/bin/env bash
# ==============================================================================
# thm-live-usb-prepare.sh — Stage the current THM daemon for a live USB run
# ==============================================================================
# Builds titan-hwm-daemon from this checkout and copies a self-contained,
# auditable bundle to a writable directory. On the booted pen, run the bundled
# thm-live-usb-run.sh to exercise the real enforcement path.
#
# Usage:
#   ./scripts/thm-live-usb-prepare.sh [TARGET_DIR]
#
# TARGET_DIR may be a Ventoy data partition or a second USB stick mounted on
# this machine. Default: /tmp/thm-live-stage
# ==============================================================================
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
THM_DIR="$REPO_DIR/titan-hwm-v3"
BUILD_DIR="$THM_DIR/build"
TARGET_ROOT="${1:-/tmp/thm-live-stage}"
BUNDLE_NAME="${THM_LIVE_BUNDLE:-thm-live-run}"
BUNDLE_DIR="$TARGET_ROOT/$BUNDLE_NAME"

die() {
    echo "[FAIL] $*" >&2
    exit 1
}

command -v cmake >/dev/null 2>&1 || die "cmake not found"
command -v sha256sum >/dev/null 2>&1 || die "sha256sum not found"
[ -d "$THM_DIR" ] || die "THM source not found at $THM_DIR"

echo "═══════════════════════════════════════════════════════════════"
echo "  THM live-USB bundle preparation"
echo "═══════════════════════════════════════════════════════════════"
echo "[1/4] Building current THM daemon..."
cmake -S "$THM_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$BUILD_DIR" -j"$(nproc)" >/dev/null

[ -x "$BUILD_DIR/titan-hwm-daemon" ] || die "daemon build failed"
[ -x "$BUILD_DIR/titan-hwm" ] || die "CLI build failed"

echo "[2/4] Creating bundle at $BUNDLE_DIR..."
rm -rf "$BUNDLE_DIR"
mkdir -p "$BUNDLE_DIR"
install -m 0755 "$BUILD_DIR/titan-hwm-daemon" "$BUNDLE_DIR/titan-hwm-daemon"
install -m 0755 "$BUILD_DIR/titan-hwm" "$BUNDLE_DIR/titan-hwm"
install -m 0755 "$REPO_DIR/scripts/thm-live-usb-run.sh" "$BUNDLE_DIR/thm-live-usb-run.sh"

if [ -f "$THM_DIR/docs/LIVE_USB_REAL_RUN.md" ]; then
    install -m 0644 "$THM_DIR/docs/LIVE_USB_REAL_RUN.md" "$BUNDLE_DIR/LIVE_USB_REAL_RUN.md"
fi

echo "[3/4] Writing provenance..."
{
    echo "commit=$(git -C "$REPO_DIR" rev-parse HEAD 2>/dev/null || echo unknown)"
    echo "branch=$(git -C "$REPO_DIR" branch --show-current 2>/dev/null || echo unknown)"
    echo "built_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "host=$(uname -a)"
    echo
    echo "sha256:"
    sha256sum "$BUNDLE_DIR/titan-hwm-daemon" "$BUNDLE_DIR/titan-hwm" \
        "$BUNDLE_DIR/thm-live-usb-run.sh"
} > "$BUNDLE_DIR/VERSION.txt"

cat > "$BUNDLE_DIR/README.txt" <<'EOF'
THM live-USB real-enforcement bundle
=====================================

Boot the ArchTitan pen, open a root terminal, then:

    cd /path/to/thm-live-run
    ./thm-live-usb-run.sh --ticks 60

The script defaults to a real run (no --dry-run). It forces destructive
reclaim and io.max OFF, checks cgroup v2 and archtitan.slice, starts four
short-lived CPU burners, runs the daemon for the requested ticks, and writes
evidence into results/<timestamp>/.

Rehearsal without enforcement writes:

    ./thm-live-usb-run.sh --dry-run --ticks 20

Copy the printed results directory or evidence.tar.gz back for analysis.
EOF

echo "[4/4] Syncing..."
sync

echo ""
echo "[✓] Bundle ready: $BUNDLE_DIR"
echo "    On the booted pen: cd <bundle> && ./thm-live-usb-run.sh --ticks 60"
echo "═══════════════════════════════════════════════════════════════"

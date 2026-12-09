#!/usr/bin/env bash
# ==============================================================================
# seed-titan-pm-db.sh — Seed /var/lib/titanpkg/installed.json for an ArchTitan
#                       ISO tree (airootfs/) or installed target root.
#
# Run this right before `mkarchiso` so every fresh ArchTitan OS installation
# starts with all first-party Titan subsystems tracked in `tpac -Q` and ready
# for seamless `sudo tpac -Syu` upgrades from day one.
#
# Usage:
#   ./scripts/seed-titan-pm-db.sh [TARGET_ROOT] [--online]
#
# Examples:
#   ./scripts/seed-titan-pm-db.sh                             # seed airootfs/ locally
#   ./scripts/seed-titan-pm-db.sh /run/media/msfvenom/ARCHTITAN
#   ./scripts/seed-titan-pm-db.sh airootfs --online           # seed from live GitHub Pages repo
# ==============================================================================
set -euo pipefail

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TARGET_ROOT="$REPO_DIR/airootfs"
MODE="local"

for arg in "$@"; do
    case "$arg" in
        --online) MODE="online" ;;
        --local)  MODE="local" ;;
        -h|--help)
            sed -n '2,18p' "$0"
            exit 0
            ;;
        *) TARGET_ROOT="$arg" ;;
    esac
done

TPAC_LIB="$REPO_DIR/airootfs/usr/local/lib/titanpkg"
TPAC_BIN="$REPO_DIR/airootfs/usr/local/bin/tpac"

if [[ ! -d "$TPAC_LIB/titanpkg" || ! -x "$TPAC_BIN" ]]; then
    echo "[-] Error: titanpkg not staged in airootfs/. Run ./scripts/install-titan-pm.sh first." >&2
    exit 1
fi

if [[ ! -d "$TARGET_ROOT" ]]; then
    echo "[-] Error: target root not found: $TARGET_ROOT" >&2
    exit 1
fi

echo "═══════════════════════════════════════════════════════════════"
echo "  ArchTitan OS — TPAC Initial Database Seeder ($MODE mode)"
echo "═══════════════════════════════════════════════════════════════"
echo "[*] Target root : $TARGET_ROOT"

if [[ "$MODE" == "online" ]]; then
    PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" -Sy
    mapfile -t PKGS < <(PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" -Sl | awk '{print $2}' | sort -u)
    if [[ ${#PKGS[@]} -eq 0 ]]; then
        echo "[-] Error: remote repository returned 0 packages." >&2
        exit 1
    fi
    echo "[*] Seeding ${#PKGS[@]} packages from live repo..."
    PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" --noconfirm -S "${PKGS[@]}"
    PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" --noconfirm -Scc >/dev/null 2>&1 || true
    echo "[✓] Seeded ${#PKGS[@]} packages into $TARGET_ROOT/var/lib/titanpkg/installed.json"
    exit 0
fi

TMP_WORK="$(mktemp -d -t titan-pm-seed.XXXXXX)"
SEED_REPOS_REL="/tmp/.titan-pm-seed-repos.$$"
SEED_REPOS_ABS="$TARGET_ROOT$SEED_REPOS_REL"
cleanup() {
    rm -rf "$TMP_WORK" "$SEED_REPOS_ABS"
    rmdir "$TARGET_ROOT/tmp" 2>/dev/null || true
}
trap cleanup EXIT

mkdir -p "$TMP_WORK/pkgs" "$TMP_WORK/repo" "$SEED_REPOS_ABS"

echo "[1/3] Building local .tpkg packages from $TARGET_ROOT..."
"$REPO_DIR/subsystems/titan-pm/packaging/build-packages.sh" \
    --source-root "$TARGET_ROOT" \
    --out "$TMP_WORK/pkgs" \
    --repo "$TMP_WORK/repo" \
    --arch x86_64 >/dev/null

# Temporary config pointing only at the local temp repo; target's /etc/titanpkg stays untouched!
python3 - "$REPO_DIR/airootfs/etc/titanpkg/titanpkg.json" "$TMP_WORK/titanpkg.json" "$SEED_REPOS_REL" <<'PY'
import json, sys
src, dst, repos_dir = sys.argv[1], sys.argv[2], sys.argv[3]
with open(src, "r", encoding="utf-8") as f:
    cfg = json.load(f)
cfg["siglevel"] = "none"
cfg["repos_dir"] = repos_dir
with open(dst, "w", encoding="utf-8") as f:
    json.dump(cfg, f, indent=2)
PY

cat > "$SEED_REPOS_ABS/archtitan.json" <<EOF
{
  "name": "archtitan",
  "server": "file://$TMP_WORK/repo",
  "enabled": true,
  "siglevel": "none"
}
EOF

echo "[2/3] Recording package ownership & SHA-256 hashes in $TARGET_ROOT/var/lib/titanpkg/..."
PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" --config "$TMP_WORK/titanpkg.json" -Sy >/dev/null
mapfile -t PKGS < <(
    PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" --config "$TMP_WORK/titanpkg.json" -Sl \
        | awk '{print $2}' | sort -u
)

PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" \
    --root "$TARGET_ROOT" \
    --config "$TMP_WORK/titanpkg.json" \
    --noconfirm -S "${PKGS[@]}" >/dev/null

# Keep target's /var/cache/titanpkg lean (no duplicate tarballs baked into ISO)
rm -rf "$TARGET_ROOT/var/cache/titanpkg/packages" "$TARGET_ROOT/var/cache/titanpkg/index" \
       "$TARGET_ROOT/var/lib/titanpkg/transactions" 2>/dev/null || true

echo "[3/3] Verifying seeded database..."
INSTALLED_COUNT="$(PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" -Q | wc -l)"
PYTHONPATH="$TPAC_LIB" "$TPAC_BIN" --root "$TARGET_ROOT" -Qk
echo "[✓] Seeded $INSTALLED_COUNT Titan packages cleanly into $TARGET_ROOT/var/lib/titanpkg/installed.json"

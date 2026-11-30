#!/usr/bin/env bash
# ==============================================================================
# thm-live-usb-run.sh — Real THM enforcement run from a booted live USB
# ==============================================================================
# This is the live-USB equivalent of the keybinding/hyprland probe scripts:
# it produces an auditable evidence bundle instead of guessing from logs.
#
# Defaults are deliberately conservative:
#   - no --dry-run  => real daemon, real cgroup writes
#   - destructive reclaim forced OFF
#   - io.max forced OFF
#   - no GPU work
#   - controlled CPU burners only, killed on exit
# ==============================================================================
set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TICKS=60
BURNER_COUNT=4
STAGE_DIR="$SCRIPT_DIR"
WORKDIR=""
DRY_RUN=0
SKIP_CGROUPS=0

CGROUP_ROOT="/sys/fs/cgroup/archtitan.slice"
SLICES=(
    archtitan-protected.slice
    archtitan-active.slice
    archtitan-latency.slice
    archtitan-background.slice
    archtitan-throttled.slice
    archtitan-frozen.slice
)

BURNER_PIDS=()
DAEMON_RC=1
RESULT=0
SUMMARY=""

die() {
    echo "[FAIL] $*" >&2
    [ -n "$SUMMARY" ] && echo "[FAIL] $*" >> "$SUMMARY"
    exit 1
}

note() {
    echo "$*"
    [ -n "$SUMMARY" ] && echo "$*" >> "$SUMMARY"
}

usage() {
    cat <<'EOF'
Usage: sudo ./thm-live-usb-run.sh [options]

  --ticks N        daemon tick count (default: 60, about 12 s)
  --burners N      CPU burner count (default: 4)
  --stage-dir DIR  directory containing titan-hwm-daemon (default: script dir)
  --workdir DIR    evidence directory override
  --dry-run        rehearsal; daemon skips enforcement writes
  --skip-cgroups   skip cgroup setup/checks (rehearsal only)
  -h, --help       show this help
EOF
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --ticks) TICKS="${2:?--ticks needs a value}"; shift 2 ;;
        --ticks=*) TICKS="${1#*=}"; shift ;;
        --burners) BURNER_COUNT="${2:?--burners needs a value}"; shift 2 ;;
        --burners=*) BURNER_COUNT="${1#*=}"; shift ;;
        --stage-dir) STAGE_DIR="${2:?--stage-dir needs a value}"; shift 2 ;;
        --stage-dir=*) STAGE_DIR="${1#*=}"; shift ;;
        --workdir) WORKDIR="${2:?--workdir needs a value}"; shift 2 ;;
        --workdir=*) WORKDIR="${1#*=}"; shift ;;
        --dry-run) DRY_RUN=1; shift ;;
        --skip-cgroups) SKIP_CGROUPS=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) die "unknown argument: $1" ;;
    esac
done

case "$TICKS" in
    ''|*[!0-9]*) die "--ticks must be a positive integer" ;;
    *) [ "$TICKS" -gt 0 ] || die "--ticks must be a positive integer" ;;
esac
case "$BURNER_COUNT" in
    ''|*[!0-9]*) die "--burners must be an integer >= 0" ;;
    *) : ;;
esac

if [ "$SKIP_CGROUPS" -eq 1 ] && [ "$DRY_RUN" -ne 1 ]; then
    die "--skip-cgroups requires --dry-run"
fi

[ "$(id -u)" -eq 0 ] || die "run this script as root: sudo $0 $*"

RUN_ID="$(date -u +%Y%m%dT%H%M%SZ)"
if [ -z "$WORKDIR" ]; then
    WORKDIR="$STAGE_DIR/results/$RUN_ID"
fi
if ! mkdir -p "$WORKDIR" 2>/dev/null || [ ! -w "$WORKDIR" ]; then
    WORKDIR="/tmp/thm-live-$RUN_ID"
    mkdir -p "$WORKDIR" || die "cannot create workdir"
fi
SUMMARY="$WORKDIR/summary.txt"
: > "$SUMMARY"

cleanup() {
    local p
    for p in "${BURNER_PIDS[@]}"; do
        # setsid gives each burner its own process group; tear down the whole
        # group so runuser/shell wrappers cannot leave an orphan CPU hog.
        kill -TERM -- "-$p" 2>/dev/null || kill "$p" 2>/dev/null || true
    done
    [ "${#BURNER_PIDS[@]}" -eq 0 ] || wait 2>/dev/null || true
}
trap cleanup EXIT INT TERM

resolve_daemon() {
    local candidates=(
        "$STAGE_DIR/titan-hwm-daemon"
        "$SCRIPT_DIR/titan-hwm-daemon"
        "/usr/local/bin/titan-hwm-daemon"
    )
    local c
    for c in "${candidates[@]}"; do
        if [ -x "$c" ]; then
            echo "$c"
            return 0
        fi
    done
    return 1
}

DAEMON="$(resolve_daemon)" || die "titan-hwm-daemon not found; use --stage-dir"

# Guardrails are forced off for this harness. This is not the mode for
# destructive memory reclaim or device-scoped io.max experiments.
unset THM_ALLOW_DESTRUCTIVE_RECLAIM
unset THM_ALLOW_IO_MAX
export THM_TELEMETRY_PATH="$WORKDIR/telemetry.json"

TELEMETRY="$THM_TELEMETRY_PATH"
DAEMON_LOG="$WORKDIR/daemon.log"

{
    echo "run_id=$RUN_ID"
    echo "started_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "mode=$( [ "$DRY_RUN" -eq 1 ] && echo dry-run || echo real-enforcement )"
    echo "skip_cgroups=$SKIP_CGROUPS"
    echo "daemon=$DAEMON"
    echo "ticks=$TICKS"
    echo "burners=$BURNER_COUNT"
    echo "workdir=$WORKDIR"
    echo "THM_ALLOW_DESTRUCTIVE_RECLAIM=<forced-unset>"
    echo "THM_ALLOW_IO_MAX=<forced-unset>"
    echo "THM_TELEMETRY_PATH=$TELEMETRY"
} >> "$SUMMARY"

if [ -f "$STAGE_DIR/VERSION.txt" ]; then
    echo "" >> "$SUMMARY"
    echo "=== bundle provenance ===" >> "$SUMMARY"
    cat "$STAGE_DIR/VERSION.txt" >> "$SUMMARY"
fi

echo "═══════════════════════════════════════════════════════════════"
if [ "$DRY_RUN" -eq 1 ]; then
    echo "  THM live USB — DRY RUN REHEARSAL"
else
    echo "  THM live USB — REAL ENFORCEMENT RUN"
fi
echo "═══════════════════════════════════════════════════════════════"
note "[*] Evidence: $WORKDIR"

check_thermal() {
    local max_mc=0 v z found=0
    for z in /sys/class/thermal/thermal_zone*/temp; do
        [ -r "$z" ] || continue
        found=1
        v="$(cat "$z" 2>/dev/null || echo 0)"
        case "$v" in
            ''|*[!0-9]*) continue ;;
        esac
        [ "$v" -gt "$max_mc" ] && max_mc="$v"
    done
    if [ "$found" -eq 1 ]; then
        note "[*] max_thermal_zone=$((max_mc / 1000))C"
        [ "$max_mc" -le 60000 ] || die "thermal zones above 60C guard; aborting"
    else
        note "[*] max_thermal_zone=unknown"
    fi
}

setup_cgroups() {
    local fstype root_controllers c current
    fstype="$(stat -fc %T /sys/fs/cgroup 2>/dev/null || echo unknown)"
    case "$fstype" in
        cgroup2|cgroup2fs) : ;;
        *) die "cgroup v2 required, got '$fstype'" ;;
    esac

    root_controllers="$(cat /sys/fs/cgroup/cgroup.controllers 2>/dev/null || true)"
    for c in cpu memory io pids; do
        grep -qw "$c" <<<"$root_controllers" || die "root controller '$c' unavailable"
    done

    if [ ! -d "$CGROUP_ROOT" ]; then
        if command -v systemctl >/dev/null 2>&1; then
            systemctl start archtitan.slice >/dev/null 2>&1 || true
            for _ in 1 2 3 4 5; do
                [ -d "$CGROUP_ROOT" ] && break
                sleep 0.2
            done
        fi
    fi

    if [ ! -d "$CGROUP_ROOT" ]; then
        note "[*] archtitan.slice missing; creating disposable hierarchy"
        mkdir -p "$CGROUP_ROOT" || die "cannot create $CGROUP_ROOT"
    else
        note "[*] using existing $CGROUP_ROOT"
    fi

    for c in cpu memory io pids; do
        current="$(cat /sys/fs/cgroup/cgroup.subtree_control 2>/dev/null || true)"
        if ! grep -qw "$c" <<<"$current"; then
            echo "+$c" > /sys/fs/cgroup/cgroup.subtree_control 2>/dev/null || true
        fi
    done

    local s
    for s in "${SLICES[@]}"; do
        mkdir -p "$CGROUP_ROOT/$s" || die "cannot create $s"
    done

    for c in cpu memory io pids; do
        current="$(cat "$CGROUP_ROOT/cgroup.subtree_control" 2>/dev/null || true)"
        if ! grep -qw "$c" <<<"$current"; then
            echo "+$c" > "$CGROUP_ROOT/cgroup.subtree_control" 2>/dev/null || true
        fi
    done

    current="$(cat "$CGROUP_ROOT/cgroup.controllers" 2>/dev/null || true)"
    for c in cpu memory io pids; do
        grep -qw "$c" <<<"$current" || die "controller '$c' not delegated to $CGROUP_ROOT"
    done
    note "[*] cgroup hierarchy ready: $(tr '\n' ' ' < "$CGROUP_ROOT/cgroup.controllers")"
}

write_value() {
    local f="$1"
    [ -f "$f" ] || return 0
    printf '%s=' "$f"
    tr '\n' ' ' < "$f"
    echo
}

snapshot_cgroups() {
    local phase="$1" s f
    {
        echo "===== $phase $(date -u +%Y-%m-%dT%H:%M:%SZ) ====="
        for s in "${SLICES[@]}"; do
            echo "--- $s"
            for f in cgroup.procs cgroup.controllers cgroup.subtree_control \
                     cpu.weight cpu.max cpu.idle io.weight io.max \
                     memory.high memory.max; do
                write_value "$CGROUP_ROOT/$s/$f"
            done
        done
    } >> "$WORKDIR/cgroup-snapshots.txt"
}

snapshot_pressure() {
    local phase="$1" p z
    {
        echo "===== $phase $(date -u +%Y-%m-%dT%H:%M:%SZ) ====="
        for p in cpu memory io; do
            echo "--- /proc/pressure/$p"
            cat "/proc/pressure/$p" 2>/dev/null || echo unavailable
        done
        echo "--- thermal"
        for z in /sys/class/thermal/thermal_zone*/temp; do
            [ -r "$z" ] && echo "$z=$(cat "$z" 2>/dev/null) mC"
        done
    } >> "$WORKDIR/pressure.txt"
}

check_guardrails() {
    local phase="$1" rc=0 lat f first procs
    lat="$CGROUP_ROOT/archtitan-latency.slice"
    if [ -d "$lat" ]; then
        if [ -f "$lat/cpu.max" ]; then
            first="$(awk '{print $1}' "$lat/cpu.max" 2>/dev/null || echo unknown)"
            if [ "$first" != "max" ]; then
                note "[FAIL] $phase: latency slice cpu.max=$(cat "$lat/cpu.max" 2>/dev/null)"
                rc=1
            fi
        fi
        if [ -f "$lat/cpu.idle" ]; then
            first="$(tr -d ' \n' < "$lat/cpu.idle" 2>/dev/null || echo unknown)"
            if [ "$first" != "0" ]; then
                note "[FAIL] $phase: latency slice cpu.idle=$first"
                rc=1
            fi
        fi
    fi

    for f in archtitan-protected.slice archtitan-active.slice archtitan-latency.slice; do
        if [ -f "$CGROUP_ROOT/$f/io.max" ] && grep -Eq '=[0-9]' "$CGROUP_ROOT/$f/io.max" 2>/dev/null; then
            note "[FAIL] $phase: io.max present on $f: $(cat "$CGROUP_ROOT/$f/io.max")"
            rc=1
        fi
    done

    procs="$CGROUP_ROOT/archtitan-frozen.slice/cgroup.procs"
    if [ -f "$procs" ] && [ -s "$procs" ]; then
        note "[FAIL] $phase: frozen slice is not empty: $(tr '\n' ' ' < "$procs")"
        rc=1
    fi

    [ "$rc" -eq 0 ] && note "[PASS] $phase guardrails clean"
    return "$rc"
}

start_burners() {
    local i p
    [ "$BURNER_COUNT" -eq 0 ] && return 0
    note "[*] Starting $BURNER_COUNT controlled CPU burners"
    : > "$WORKDIR/burners.txt"
    for ((i = 0; i < BURNER_COUNT; i++)); do
        # setsid makes each burner its own session-tree root. Prefer the
        # live ISO's archtitan user so THM's observation fallback admits the
        # job without waiting for a high-CPU root-owned exemption.
        local uid gid
        uid="$(id -u archtitan 2>/dev/null || echo)"
        gid="$(id -g archtitan 2>/dev/null || echo)"
        if command -v setsid >/dev/null 2>&1 && \
           command -v setpriv >/dev/null 2>&1 && \
           [ -n "$uid" ] && [ -n "$gid" ]; then
            # setpriv execs the shell directly, so the PID we track is the
            # actual uid>=1000 CPU burner rather than a runuser wrapper.
            setsid setpriv --reuid="$uid" --regid="$gid" --clear-groups \
                sh -c 'while :; do :; done' </dev/null >/dev/null 2>&1 &
        elif command -v setsid >/dev/null 2>&1 && \
             command -v runuser >/dev/null 2>&1 && \
             id archtitan >/dev/null 2>&1; then
            setsid runuser -u archtitan -- sh -c 'while :; do :; done' \
                </dev/null >/dev/null 2>&1 &
        elif command -v setsid >/dev/null 2>&1; then
            setsid sh -c 'while :; do :; done' </dev/null >/dev/null 2>&1 &
        else
            sh -c 'while :; do :; done' </dev/null >/dev/null 2>&1 &
        fi
        p=$!
        BURNER_PIDS+=("$p")
        echo "$p" >> "$WORKDIR/burners.txt"
    done
    sleep 1
    ps -o pid,ppid,sid,uid,stat,comm,args -p "${BURNER_PIDS[*]}" \
        >> "$WORKDIR/burners_ps.txt" 2>/dev/null || true
    ps -eo pid,ppid,sid,uid,stat,comm,args 2>/dev/null | \
        grep -E 'setpriv|runuser|while :' | grep -v grep \
        >> "$WORKDIR/burners_tree.txt" 2>/dev/null || true
}

run_daemon() {
    local args=(--ticks "$TICKS") runner=() rc=0
    [ "$DRY_RUN" -eq 1 ] && args=(--dry-run "${args[@]}")
    if command -v timeout >/dev/null 2>&1; then
        runner=(timeout "$((TICKS * 4 + 30))")
    fi
    note "[*] Running: ${runner[*]} $DAEMON ${args[*]}"
    "${runner[@]}" "$DAEMON" "${args[@]}" 2>&1 | tee "$DAEMON_LOG"
    rc=${PIPESTATUS[0]}
    DAEMON_RC="$rc"
    note "daemon_exit_code=$rc"
}

check_thermal
if [ "$SKIP_CGROUPS" -eq 1 ]; then
    note "[*] cgroup setup/checks skipped (rehearsal only)"
else
    setup_cgroups
fi
snapshot_pressure before
snapshot_cgroups before
if [ "$SKIP_CGROUPS" -eq 0 ]; then
    check_guardrails before || die "guardrail precheck failed"
fi

if pgrep -x Hyprland >/dev/null 2>&1; then
    note "[*] Hyprland detected; live window context may be available"
else
    note "[*] No Hyprland detected; headless context path expected"
fi

start_burners
run_daemon
sleep 1

snapshot_pressure after
snapshot_cgroups after

if [ "$DAEMON_RC" -ne 0 ]; then
    note "[FAIL] daemon did not exit cleanly"
    RESULT=1
else
    note "[PASS] daemon exited cleanly"
fi

if [ "$SKIP_CGROUPS" -eq 0 ] && grep -q "archtitan.slice not found" "$DAEMON_LOG" 2>/dev/null; then
    note "[FAIL] daemon reported missing archtitan.slice"
    RESULT=1
fi

if [ "$DRY_RUN" -eq 0 ] && [ "$SKIP_CGROUPS" -eq 0 ] && ! grep -q "hierarchy ready" "$DAEMON_LOG" 2>/dev/null; then
    note "[WARN] daemon log did not report 'hierarchy ready'"
fi

if [ -s "$TELEMETRY" ]; then
    note "[PASS] telemetry written: $TELEMETRY"
elif [ "$TICKS" -lt 5 ]; then
    note "[WARN] telemetry not written; 1 Hz publish needs at least 5 ticks"
else
    note "[FAIL] telemetry missing or empty"
    RESULT=1
fi

if [ "$SKIP_CGROUPS" -eq 1 ]; then
    note "[*] post-run cgroup guardrails skipped (rehearsal only)"
elif check_guardrails after; then
    :
else
    RESULT=1
fi

note "result=$( [ "$RESULT" -eq 0 ] && echo PASS || echo FAIL )"
note "completed_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"

ARCHIVE_DIR="$(dirname "$WORKDIR")"
ARCHIVE_NAME="thm-live-$(basename "$WORKDIR").tar.gz"
ARCHIVE="$ARCHIVE_DIR/$ARCHIVE_NAME"
if command -v tar >/dev/null 2>&1; then
    tar -czf "$ARCHIVE" -C "$ARCHIVE_DIR" "$(basename "$WORKDIR")" 2>/dev/null || ARCHIVE="unavailable"
else
    ARCHIVE="unavailable"
fi

sync || true

echo ""
echo "═══════════════════════════════════════════════════════════════"
echo "  $( [ "$RESULT" -eq 0 ] && echo '[✓] THM live run PASS' || echo '[!] THM live run FAIL' )"
echo "  Evidence : $WORKDIR"
echo "  Archive  : $ARCHIVE"
echo "  Send back: summary.txt, daemon.log, telemetry.json, cgroup-snapshots.txt, pressure.txt"
echo "═══════════════════════════════════════════════════════════════"

exit "$RESULT"

#!/usr/bin/env bash
# thm_nvme_soak.sh — long-duration THM + NVMe I/O pressure soak
#
# WARNING: writes a bounded file set to the target filesystem for hours.
# This consumes SSD endurance. Use --dry-run first. Real runs require both
# --yes and CONFIRM_NVME_ENDURANCE=1.
set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

DURATION=25200          # 7h
TARGET="/var/tmp/thm-nvme-soak"
OUT_ROOT="/tmp/opencode/thm-nvme-soak"
FILE_GIB=16
JOBS=4
TEMP_ABORT_C=82
RATE_MIB=0             # fio rate cap per job and per direction
START_TEMP_LIMIT_C=60
DAEMON_BIN="${THM_DAEMON:-$REPO_ROOT/titan-hwm-v3/build/titan-hwm-daemon}"
NVME_DEV="${NVME_DEV:-}"
DRY_RUN=0
YES=0
KEEP_FILES=0
USE_EXISTING_DAEMON=0

RUN_ID="$(date -u +%Y%m%dT%H%M%SZ)"
OUT="$OUT_ROOT/$RUN_ID"
ABORT_REASON=""
RUN_RESULT="UNKNOWN"
DAEMON_PID=""
DAEMON_STARTED=0
FIO_PID=""
SAMPLER_PID=""
DONE_FILE="$OUT/.sampler_done"
ABORT_FILE="$OUT/.abort_reason"
FIO_PID_FILE="$OUT/.fio_pid"
CGROUP_ROOT="/sys/fs/cgroup/archtitan.slice"

log() { printf '%s\n' "$*"; }
die() { printf '[FATAL] %s\n' "$*" >&2; exit 2; }
need_cmd() { command -v "$1" >/dev/null 2>&1 || die "missing required command: $1"; }
# pgrep -x cannot match names longer than 15 chars; use full cmdline matching.
# The bracket keeps this helper from matching its own pgrep command.
daemon_pids() { pgrep -f '(^|/)[t]itan-hwm-daemon( |$)' || true; }

usage() {
    cat <<'EOF'
Usage: sudo thm_nvme_soak.sh [options]

Options:
  --duration SECONDS       Total soak duration (default 25200 = 7h)
  --target DIR             Directory for fio files (must be on NVMe; default /var/tmp/thm-nvme-soak)
  --out-root DIR           Evidence root (default /tmp/opencode/thm-nvme-soak)
  --file-size-gib N        Total fio file size across jobs (default 16)
  --jobs N                 Number of fio jobs/files (default 4)
  --temp-abort C           Abort if any thermal zone exceeds this (default 82)
  --rate-mib N             Optional fio rate cap in MiB/s per job and per direction
                           (default 0 = unlimited; randrw can approach 2x aggregate)
  --daemon PATH            THM daemon binary override
  --use-existing-daemon    Do not start/stop a THM daemon; require one already running
  --keep-files             Keep fio files after the run (default: delete)
  --dry-run                Short 30s rehearsal; no endurance confirmation required
  --yes                    Confirm deliberate heavy write load (real runs only)
  -h, --help               Show this help

Real runs additionally require: CONFIRM_NVME_ENDURANCE=1
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --duration) DURATION="${2:?}"; shift 2 ;;
        --target) TARGET="${2:?}"; shift 2 ;;
        --out-root) OUT_ROOT="${2:?}"; shift 2 ;;
        --file-size-gib) FILE_GIB="${2:?}"; shift 2 ;;
        --jobs) JOBS="${2:?}"; shift 2 ;;
        --temp-abort) TEMP_ABORT_C="${2:?}"; shift 2 ;;
        --rate-mib) RATE_MIB="${2:?}"; shift 2 ;;
        --daemon) DAEMON_BIN="${2:?}"; shift 2 ;;
        --use-existing-daemon) USE_EXISTING_DAEMON=1; shift ;;
        --keep-files) KEEP_FILES=1; shift ;;
        --dry-run) DRY_RUN=1; shift ;;
        --yes) YES=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) die "unknown option: $1" ;;
    esac
done

if [[ "$DRY_RUN" -eq 1 ]]; then
    DURATION=30
    FILE_GIB=2
    JOBS=2
    TEMP_ABORT_C=90
fi

[[ "$DURATION" =~ ^[0-9]+$ ]] && (( DURATION > 0 )) || die "duration must be a positive integer"
[[ "$FILE_GIB" =~ ^[0-9]+$ ]] && (( FILE_GIB > 0 )) || die "file-size-gib must be a positive integer"
[[ "$JOBS" =~ ^[0-9]+$ ]] && (( JOBS > 0 )) || die "jobs must be a positive integer"
[[ "$TEMP_ABORT_C" =~ ^[0-9]+$ ]] || die "temp-abort must be an integer"
[[ "$RATE_MIB" =~ ^[0-9]+$ ]] || die "rate-mib must be a non-negative integer"

if [[ "$DRY_RUN" -eq 0 ]]; then
    (( YES == 1 )) || die "real runs require --yes"
    [[ "${CONFIRM_NVME_ENDURANCE:-0}" == "1" ]] || \
        die "real runs require CONFIRM_NVME_ENDURANCE=1 (this writes TBs to the SSD)"
fi

(( EUID == 0 )) || die "must run as root (cgroup writes and telemetry)"
need_cmd fio
need_cmd python3
command -v nvme >/dev/null 2>&1 || log "[WARN] nvme-cli missing; SMART temperature/critical warnings will be unavailable"

START_MAX_C="$(awk '{if($1>m)m=$1} END{printf "%.1f", m/1000}' /sys/class/thermal/thermal_zone*/temp 2>/dev/null || printf '0')"
if awk -v t="$START_MAX_C" -v lim="$START_TEMP_LIMIT_C" 'BEGIN{exit !(t>lim)}'; then
    die "host too hot to start long soak: ${START_MAX_C}C > ${START_TEMP_LIMIT_C}C"
fi
log "[preflight] start_max_temp_c=${START_MAX_C}C (limit ${START_TEMP_LIMIT_C}C)"

mkdir -p "$OUT"
rm -f "$DONE_FILE"
: > "$ABORT_FILE"
: > "$FIO_PID_FILE"

# ── Target/NVMe preflight ─────────────────────────────────────────────────────
[[ -e "$TARGET" && ! -d "$TARGET" ]] && die "target exists but is not a directory: $TARGET"
mkdir -p "$TARGET"
[[ -d "$TARGET" ]] || die "could not create target directory: $TARGET"

TARGET_SRC="$(findmnt -no SOURCE -T "$TARGET" 2>/dev/null || true)"
case "$TARGET_SRC" in
    /dev/nvme*) : ;;
    *) die "target '$TARGET' is not on an NVMe filesystem (source='$TARGET_SRC')" ;;
esac

if [[ -z "$NVME_DEV" ]]; then
    PARENT="$(lsblk -no PKNAME "$TARGET_SRC" 2>/dev/null | head -1 || true)"
    [[ -n "$PARENT" ]] && NVME_DEV="/dev/$PARENT"
fi
[[ -n "$NVME_DEV" && -e "$NVME_DEV" ]] || die "could not resolve NVMe device; set NVME_DEV=/dev/nvmeN"

FREE_BYTES="$(df -B1 "$TARGET" | awk 'NR==2 {print $4}')"
NEEDED_GIB=$(( FILE_GIB + 8 ))
NEEDED_BYTES=$(( NEEDED_GIB * 1024 * 1024 * 1024 ))
(( FREE_BYTES >= NEEDED_BYTES )) || \
    die "need at least ${NEEDED_GIB} GiB free on target; have $(( FREE_BYTES / 1024 / 1024 / 1024 )) GiB"

log "[preflight] target=$TARGET source=$TARGET_SRC nvme=$NVME_DEV"
log "[preflight] duration=${DURATION}s file_size=${FILE_GIB}GiB jobs=$JOBS rate=${RATE_MIB}MiB/s per-job/per-direction temp_abort=${TEMP_ABORT_C}C"
if [[ "$DRY_RUN" -eq 0 ]]; then
    log "[preflight] WARNING: estimated NAND writes for a 7h heavy run: several TB to >10 TB"
    log "[preflight] WARNING: endurance accounting is device-dependent; final actual TBW is in summary.txt"
fi

# ── Cguard helpers ────────────────────────────────────────────────────────────
slice_file() { printf '%s/%s/%s\n' "$CGROUP_ROOT" "$1" "$2"; }
slice_value() {
    local f
    f="$(slice_file "$1" "$2")"
    [[ -r "$f" ]] && tr -d '\n' < "$f" || true
}
proc_count() {
    local v="$1"
    [[ -n "$v" ]] && awk '{print NF}' <<<"$v" || printf '0'
}
write_cgroup_snapshot() {
    local label="$1" out="$2" s f
    {
        printf '===== %s %s =====\n' "$label" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
        for s in protected active latency background throttled frozen; do
            printf -- '--- archtitan-%s.slice\n' "$s"
            for f in cgroup.procs cpu.weight cpu.max cpu.idle io.weight io.max memory.high memory.max; do
                printf '%s=%s\n' "$f" "$(slice_value "archtitan-$s.slice" "$f")"
            done
        done
    } >> "$out"
}
write_pressure_snapshot() {
    local label="$1" out="$2" z t
    {
        printf '===== %s %s =====\n' "$label" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
        for z in cpu memory io; do
            printf -- '--- /proc/pressure/%s\n' "$z"
            cat "/proc/pressure/$z" 2>/dev/null || true
        done
        printf -- '--- thermal\n'
        for t in /sys/class/thermal/thermal_zone*/temp; do
            [[ -r "$t" ]] && printf '%s=%s mC\n' "$t" "$(cat "$t")"
        done
    } >> "$out"
}
write_smart() {
    local label="$1" out="$2"
    {
        printf '===== %s %s =====\n' "$label" "$(date -u +%Y-%m-%dT%H:%M:%SZ)"
        if command -v nvme >/dev/null 2>&1; then
            timeout 10s nvme smart-log "$NVME_DEV" 2>&1 || true
        else
            printf 'nvme-cli unavailable\n'
        fi
    } >> "$out"
}
check_guardrails() {
    local label="$1"
    local lat_max lat_idle prot_io act_io lat_io frozen_procs
    write_cgroup_snapshot "$label" "$OUT/cgroup-guardrails.txt"
    lat_max="$(slice_value archtitan-latency.slice cpu.max)"
    lat_idle="$(slice_value archtitan-latency.slice cpu.idle)"
    prot_io="$(slice_value archtitan-protected.slice io.max)"
    act_io="$(slice_value archtitan-active.slice io.max)"
    lat_io="$(slice_value archtitan-latency.slice io.max)"
    frozen_procs="$(slice_value archtitan-frozen.slice cgroup.procs)"
    if [[ "$lat_max" != "max 100000" || "$lat_idle" != "0" ]]; then
        printf 'latency slice guardrail violated: cpu.max=%q cpu.idle=%q\n' "$lat_max" "$lat_idle" > "$ABORT_FILE"
        return 1
    fi
    if [[ -n "$prot_io" || -n "$act_io" || -n "$lat_io" ]]; then
        printf 'io.max guardrail violated: protected=%q active=%q latency=%q\n' "$prot_io" "$act_io" "$lat_io" > "$ABORT_FILE"
        return 1
    fi
    if [[ -n "$frozen_procs" ]]; then
        printf 'frozen slice is not empty: %q\n' "$frozen_procs" > "$ABORT_FILE"
        return 1
    fi
    return 0
}

# Ensure the ArchTitan cgroup tree exists on a plain host before telemetry/snapshots.
mkdir -p "$CGROUP_ROOT"
for s in protected active latency background throttled frozen; do
    mkdir -p "$CGROUP_ROOT/archtitan-$s.slice"
done
printf '+cpu +io +memory +pids\n' > "$CGROUP_ROOT/cgroup.subtree_control" 2>/dev/null || true

# ── Daemon ────────────────────────────────────────────────────────────────────
if [[ "$USE_EXISTING_DAEMON" -eq 1 ]]; then
    DAEMON_PID="$(daemon_pids | head -1 || true)"
    [[ -n "$DAEMON_PID" ]] || die "--use-existing-daemon requested but no titan-hwm-daemon found"
    log "[daemon] using existing PID $DAEMON_PID"
else
    [[ -x "$DAEMON_BIN" ]] || die "daemon binary not executable: $DAEMON_BIN"
    if [[ -n "$(daemon_pids)" ]]; then
        die "a titan-hwm-daemon is already running; stop it or use --use-existing-daemon"
    fi
    THM_TELEMETRY_PATH="$OUT/telemetry.json" nohup "$DAEMON_BIN" > "$OUT/daemon.log" 2>&1 &
    DAEMON_PID=$!
    DAEMON_STARTED=1
    sleep 3
    kill -0 "$DAEMON_PID" 2>/dev/null || die "daemon exited during startup; see $OUT/daemon.log"
    log "[daemon] started PID $DAEMON_PID"
fi

# The slice tree is created above; confirm it before taking guardrail snapshots.
for ((wait_i = 0; wait_i < 15; wait_i++)); do
    [[ -d "$CGROUP_ROOT" ]] && break
    sleep 1
done
[[ -d "$CGROUP_ROOT" ]] || die "missing $CGROUP_ROOT after daemon startup"
check_guardrails before || die "$(cat "$ABORT_FILE")"
write_pressure_snapshot before "$OUT/pressure.txt"
write_smart before "$OUT/nvme-smart.txt"

# ── Sampler ───────────────────────────────────────────────────────────────────
sample_once() {
    local ts max_temp nvme_temp cw smart psi_cpu_s psi_cpu_f psi_io_s psi_io_f psi_mem_s psi_mem_f
    local disk_line disk_read disk_write tel
    local prot active lat bg thr frz
    ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    max_temp="$(awk '{if($1>m)m=$1} END{printf "%.1f", m/1000}' /sys/class/thermal/thermal_zone*/temp 2>/dev/null || printf '0')"
    nvme_temp=""; cw=""; smart=""
    if command -v nvme >/dev/null 2>&1; then
        smart="$(timeout 5s nvme smart-log "$NVME_DEV" 2>/dev/null || true)"
        nvme_temp="$(awk '/^temperature/ {print $3; exit}' <<<"$smart")"
        cw="$(awk '/^critical_warning/ {print $3; exit}' <<<"$smart")"
    fi
    psi_cpu_s="$(awk '/^some /{split($2,a,"="); print a[2]; exit}' /proc/pressure/cpu 2>/dev/null || true)"
    psi_cpu_f="$(awk '/^full /{split($2,a,"="); print a[2]; exit}' /proc/pressure/cpu 2>/dev/null || true)"
    psi_io_s="$(awk '/^some /{split($2,a,"="); print a[2]; exit}' /proc/pressure/io 2>/dev/null || true)"
    psi_io_f="$(awk '/^full /{split($2,a,"="); print a[2]; exit}' /proc/pressure/io 2>/dev/null || true)"
    psi_mem_s="$(awk '/^some /{split($2,a,"="); print a[2]; exit}' /proc/pressure/memory 2>/dev/null || true)"
    psi_mem_f="$(awk '/^full /{split($2,a,"="); print a[2]; exit}' /proc/pressure/memory 2>/dev/null || true)"
    disk_line="$(awk -v d="$(basename "$NVME_DEV")" '$3==d {print; exit}' /proc/diskstats 2>/dev/null || true)"
    disk_read="$(awk '{print $6}' <<<"$disk_line")"; disk_write="$(awk '{print $10}' <<<"$disk_line")"
    prot="$(proc_count "$(slice_value archtitan-protected.slice cgroup.procs)")"
    active="$(proc_count "$(slice_value archtitan-active.slice cgroup.procs)")"
    lat="$(proc_count "$(slice_value archtitan-latency.slice cgroup.procs)")"
    bg="$(proc_count "$(slice_value archtitan-background.slice cgroup.procs)")"
    thr="$(proc_count "$(slice_value archtitan-throttled.slice cgroup.procs)")"
    frz="$(proc_count "$(slice_value archtitan-frozen.slice cgroup.procs)")"
    tel="$(python3 - "$OUT/telemetry.json" <<'PY' 2>/dev/null || printf '0,,'
import json, sys
try:
    d = json.load(open(sys.argv[1]))
    print(d.get('workload_count', 0), d.get('cpu', {}).get('pressure', ''), d.get('io', {}).get('pressure', ''), sep=',')
except Exception:
    print('0,,' )
PY
)"
    IFS=',' read -r tel_wl tel_cpu tel_io <<<"$tel"
    printf '%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n' \
        "$ts" "$max_temp" "$nvme_temp" "$cw" \
        "$psi_cpu_s" "$psi_cpu_f" "$psi_io_s" "$psi_io_f" "$psi_mem_s" "$psi_mem_f" \
        "$disk_read" "$disk_write" "$prot" "$active" "$lat" "$bg" "$thr" "$frz" \
        "$tel_wl" "$tel_cpu" "$tel_io" >> "$OUT/samples.csv"

    if awk -v t="$max_temp" -v lim="$TEMP_ABORT_C" 'BEGIN{exit !(t>lim)}'; then
        printf 'thermal abort: %.1fC > %sC\n' "$max_temp" "$TEMP_ABORT_C" > "$ABORT_FILE"
        return 1
    fi
    if [[ -n "$cw" && "$cw" != "0x00" && "$cw" != "0" ]]; then
        printf 'NVMe SMART critical_warning=%s\n' "$cw" > "$ABORT_FILE"
        return 1
    fi
    if [[ -n "$nvme_temp" && "$nvme_temp" =~ ^[0-9]+$ ]] && (( nvme_temp >= TEMP_ABORT_C )); then
        printf 'NVMe SMART temperature %sC >= %sC\n' "$nvme_temp" "$TEMP_ABORT_C" > "$ABORT_FILE"
        return 1
    fi
    if [[ -n "$(slice_value archtitan-latency.slice cpu.max)" && \
          "$(slice_value archtitan-latency.slice cpu.max)" != "max 100000" ]]; then
        printf 'latency cpu.max changed: %s\n' "$(slice_value archtitan-latency.slice cpu.max)" > "$ABORT_FILE"
        return 1
    fi
    if [[ "$(slice_value archtitan-latency.slice cpu.idle)" != "0" ]]; then
        printf 'latency cpu.idle changed: %s\n' "$(slice_value archtitan-latency.slice cpu.idle)" > "$ABORT_FILE"
        return 1
    fi
    for s in protected active latency; do
        if [[ -n "$(slice_value "archtitan-$s.slice" io.max)" ]]; then
            printf 'io.max appeared on %s\n' "$s" > "$ABORT_FILE"
            return 1
        fi
    done
    return 0
}

printf 'ts,max_temp_c,nvme_temp_c,critical_warning,psi_cpu_some,psi_cpu_full,psi_io_some,psi_io_full,psi_mem_some,psi_mem_full,disk_read_sectors,disk_write_sectors,protected_procs,active_procs,latency_procs,background_procs,throttled_procs,frozen_procs,telemetry_workloads,telemetry_cpu_pressure,telemetry_io_pressure\n' > "$OUT/samples.csv"

(
    trap '' TERM
    while [[ ! -f "$DONE_FILE" ]]; do
        if ! sample_once; then
            fpid="$(cat "$FIO_PID_FILE" 2>/dev/null || true)"
            [[ -n "$fpid" ]] && kill -TERM "$fpid" 2>/dev/null || true
            break
        fi
        sleep 10
    done
) &
SAMPLER_PID=$!

# ── fio workload ──────────────────────────────────────────────────────────────
PER_GIB=$(( (FILE_GIB + JOBS - 1) / JOBS ))
FIO_FILES=()
for ((i = 1; i <= JOBS; i++)); do
    f="$TARGET/thm-soak-$i"
    FIO_FILES+=("$f")
    if [[ ! -s "$f" ]]; then
        fallocate -l "${PER_GIB}G" "$f" 2>/dev/null || truncate -s "${PER_GIB}G" "$f"
    fi
done

write_fio_job() {
    local path="$1" rw="$2" rwmix="$3" bs="$4" iodepth="$5" runtime="$6" i f
    : > "$path"
    {
        printf '[global]\n'
        printf 'ioengine=libaio\n'
        printf 'direct=1\n'
        printf 'group_reporting=1\n'
        printf 'time_based=1\n'
        printf 'runtime=%s\n' "$runtime"
        printf 'randrepeat=1\n'
        if (( RATE_MIB > 0 )); then printf 'rate=%sM\n' "$RATE_MIB"; fi
        if [[ -n "$rwmix" ]]; then printf 'rwmixwrite=%s\n' "$rwmix"; fi
    } >> "$path"
    for ((i = 1; i <= JOBS; i++)); do
        f="${FIO_FILES[$((i-1))]}"
        {
            printf '\n[job%d]\n' "$i"
            printf 'filename=%s\n' "$f"
            printf 'rw=%s\n' "$rw"
            printf 'bs=%s\n' "$bs"
            printf 'iodepth=%s\n' "$iodepth"
            printf 'size=%sG\n' "$PER_GIB"
        } >> "$path"
    done
}

if (( DURATION >= 300 )); then WARMUP=60; else WARMUP=$(( DURATION / 5 )); fi
SOAK=$(( (DURATION - WARMUP) * 9 / 10 ))
BURST=$(( DURATION - WARMUP - SOAK ))

write_fio_job "$OUT/fio-warmup.fio" write "" 1M 16 "$WARMUP"
write_fio_job "$OUT/fio-soak.fio" randrw 30 128k 16 "$SOAK"
write_fio_job "$OUT/fio-burst.fio" randwrite "" 64k 32 "$BURST"

run_fio_phase() {
    local name="$1"
    log "[fio] starting $name ($(awk "/^runtime=/{print \$1}" "$OUT/fio-$name.fio" | cut -d= -f2)s)"
    fio "$OUT/fio-$name.fio" --output-format=json --output="$OUT/fio-$name.json" \
        > "$OUT/fio-$name.log" 2>&1 &
    FIO_PID=$!
    printf '%s\n' "$FIO_PID" > "$FIO_PID_FILE"
    local rc=0
    wait "$FIO_PID" || rc=$?
    FIO_PID=""
    : > "$FIO_PID_FILE"
    if (( rc != 0 )); then
        log "[fio] $name exited rc=$rc"
        return "$rc"
    fi
    log "[fio] $name complete"
}

RUN_RC=0
run_fio_phase warmup || RUN_RC=$?
if (( RUN_RC == 0 )); then run_fio_phase soak || RUN_RC=$?; fi
if (( RUN_RC == 0 )); then run_fio_phase burst || RUN_RC=$?; fi

if [[ -s "$ABORT_FILE" ]]; then
    ABORT_REASON="$(tr '\n' ' ' < "$ABORT_FILE")"
    RUN_RESULT="ABORT"
    RUN_RC=99
elif (( RUN_RC == 0 )); then
    RUN_RESULT="PASS"
else
    RUN_RESULT="FAIL"
fi

touch "$DONE_FILE"
[[ -n "$SAMPLER_PID" ]] && wait "$SAMPLER_PID" 2>/dev/null || true

write_cgroup_snapshot after "$OUT/cgroup-guardrails.txt"
write_pressure_snapshot after "$OUT/pressure.txt"
write_smart after "$OUT/nvme-smart.txt"
check_guardrails after || true

python3 - "$OUT" "$RUN_ID" "$DURATION" "$TARGET" "$NVME_DEV" "$JOBS" "$FILE_GIB" "$RUN_RESULT" "$RUN_RC" "$ABORT_REASON" "$TEMP_ABORT_C" "$RATE_MIB" <<'PY'
import csv, json, os, sys
from datetime import datetime
out, run_id, duration, target, nvme, jobs, gib, result, rc, abort, temp_limit, rate_mib = sys.argv[1:]
totals = {"read": 0, "write": 0}
for phase in ("warmup", "soak", "burst"):
    path = os.path.join(out, f"fio-{phase}.json")
    if not os.path.exists(path):
        continue
    try:
        d = json.load(open(path))
        for job in d.get("jobs", []):
            totals["read"] += int(job.get("read", {}).get("io_bytes", 0) or 0)
            totals["write"] += int(job.get("write", {}).get("io_bytes", 0) or 0)
    except Exception as e:
        print(f"# failed to parse {path}: {e}", file=sys.stderr)
samples = []
csv_path = os.path.join(out, "samples.csv")
if os.path.exists(csv_path):
    with open(csv_path, newline="") as f:
        samples = list(csv.DictReader(f))
max_temp = max((float(r["max_temp_c"]) for r in samples if r.get("max_temp_c")), default=0.0)
nvme_temps = [float(r["nvme_temp_c"]) for r in samples if r.get("nvme_temp_c")]
crit = sorted({r.get("critical_warning", "") for r in samples if r.get("critical_warning", "")})
elapsed_s = 0.0
disk_read_gib = 0.0
disk_write_gib = 0.0
if samples:
    try:
        fmt = "%Y-%m-%dT%H:%M:%SZ"
        elapsed_s = (datetime.strptime(samples[-1]["ts"], fmt) - datetime.strptime(samples[0]["ts"], fmt)).total_seconds()
        r0 = int(samples[0]["disk_read_sectors"]); r1 = int(samples[-1]["disk_read_sectors"])
        w0 = int(samples[0]["disk_write_sectors"]); w1 = int(samples[-1]["disk_write_sectors"])
        disk_read_gib = (r1 - r0) * 512 / 1024**3
        disk_write_gib = (w1 - w0) * 512 / 1024**3
    except Exception:
        pass
lines = [
    f"run_id={run_id}",
    "mode=nvme-heavy-soak",
    f"result={result}",
    f"fio_rc={rc}",
    f"abort_reason={abort or 'none'}",
    f"duration_requested_s={duration}",
    f"sample_elapsed_s={elapsed_s:.0f}",
    f"target={target}",
    f"nvme={nvme}",
    f"jobs={jobs}",
    f"total_file_gib={gib}",
    f"temp_abort_c={temp_limit}",
    f"rate_mib={rate_mib}",
    "rate_scope=per-job-per-direction",
    f"sample_count={len(samples)}",
    f"max_thermal_zone_c={max_temp:.1f}",
    f"max_nvme_smart_temp_c={max(nvme_temps) if nvme_temps else 'n/a'}",
    f"nvme_critical_warnings={','.join(crit) if crit else 'none'}",
    f"fio_total_read_gib={totals['read'] / 1024**3:.2f}",
    f"fio_total_write_gib={totals['write'] / 1024**3:.2f}",
    f"fio_total_write_tb={totals['write'] / 1024**4:.3f}",
    f"observed_disk_read_gib={disk_read_gib:.2f}",
    f"observed_disk_write_gib={disk_write_gib:.2f}",
    "evidence=samples.csv,cgroup-guardrails.txt,pressure.txt,nvme-smart.txt,telemetry.json,daemon.log,fio-*.json,fio-*.log",
]
open(os.path.join(out, "summary.txt"), "w").write("\n".join(lines) + "\n")
PY

log "[result] $RUN_RESULT (rc=$RUN_RC)"
log "[evidence] $OUT"
log "[summary] $OUT/summary.txt"

cleanup() {
    local rc="$1"
    trap - EXIT
    [[ -n "$SAMPLER_PID" ]] && kill -TERM "$SAMPLER_PID" 2>/dev/null || true
    [[ -n "$FIO_PID" ]] && kill -TERM "$FIO_PID" 2>/dev/null || true
    if [[ "$DAEMON_STARTED" -eq 1 && -n "$DAEMON_PID" ]]; then
        kill -TERM "$DAEMON_PID" 2>/dev/null || true
        wait "$DAEMON_PID" 2>/dev/null || true
    fi
    if [[ "$KEEP_FILES" -eq 0 ]]; then
        rm -f "$TARGET"/thm-soak-* 2>/dev/null || true
    fi
    exit "$rc"
}
trap 'cleanup $?' EXIT
exit "$RUN_RC"

# THM host NVMe heavy-duty soak harness

`benchmarks/thm_nvme_soak.sh` is a long-duration real-enforcement soak for the
THM daemon plus file-based NVMe I/O pressure.

The harness was validated on **2026-12-02** with a completed **1-hour host NVMe
run at an 80 MiB/s per-direction fio cap** (`PASS`). The full 7-hour default is
still a thermal-endurance test: earlier 100 MiB/s and 150 MiB/s attempts on this
host aborted at the 80°C NVMe limit. Use the 1-hour result as the current clean
host baseline, not as a claim that 7 hours is safe on every machine.

## Why file-based, not raw NVMe

The host OS is on `nvme0n1` (`/dev/nvme0n1p2` mounted at `/`). The harness writes
bounded files under `/var/tmp/thm-nvme-soak`, which exercises the NVMe through
the normal filesystem and block layer without risking a typo that destroys the
root filesystem. Raw `/dev/nvme0n1` writes are intentionally unsupported.

## Endurance warning

A 7h random-write test consumes SSD NAND lifetime. Depending on drive speed and
write mix, this can mean several TB to >10 TB written in one run. That is the
TBW (terabytes written) endurance budget. The harness therefore requires both:

```bash
--yes
CONFIRM_NVME_ENDURANCE=1
```

for any real run. A short rehearsal uses `--dry-run` (30s) and does not require
those confirmations. Final actual read/write totals are parsed from fio JSON
into `summary.txt`.

## Prerequisites

```bash
sudo pacman -S --needed fio nvme-cli
```

Start with a cool machine. The harness aborts immediately if any thermal zone
is already above 60°C, and monitors thermal zones, NVMe SMART temperature, and
SMART critical warnings throughout the run.

## Usage

Rehearsal (30s, 2 GiB, 2 jobs, no endurance confirmation):

```bash
cd /home/msfvenom/custom-os-build-io
sudo ./titan-hwm-v3/benchmarks/thm_nvme_soak.sh --dry-run
```

Validated 1-hour host run:

```bash
cd /home/msfvenom/custom-os-build-io
sudo env CONFIRM_NVME_ENDURANCE=1 \
  ./titan-hwm-v3/benchmarks/thm_nvme_soak.sh --yes --duration 3600 \
  --file-size-gib 4 --jobs 1 --rate-mib 80 --temp-abort 80
```

Full 7-hour run (only on a host that can sustain it):

```bash
cd /home/msfvenom/custom-os-build-io
sudo env CONFIRM_NVME_ENDURANCE=1 \
  ./titan-hwm-v3/benchmarks/thm_nvme_soak.sh --yes --duration 25200
```

Use `sudo env ...` so the confirmation variable survives sudo's environment reset.

Useful overrides:

- `--target DIR` — file directory, must resolve to `/dev/nvme*`.
- `--out-root DIR` — evidence root, default `/tmp/opencode/thm-nvme-soak`.
- `--file-size-gib N` — total fio file size, default 16 GiB.
- `--jobs N` — fio jobs/files, default 4.
- `--temp-abort C` — abort threshold, default 82°C.
- `--rate-mib N` — optional fio rate cap in MiB/s per job and per direction;
  useful on thermally constrained hosts. fio applies the cap per direction on
  mixed read/write jobs, so the aggregate rate can be roughly 2× the cap with
  `randrw` and higher with multiple jobs.
- `--daemon PATH` — THM daemon binary override.
- `--use-existing-daemon` — monitor an already-running daemon instead of starting one.
- `--keep-files` — keep fio files (default: delete after run).

## Phases

| Phase | Default runtime | Workload |
|---|---:|---|
| warmup | 60s | 1 MiB sequential writes, `iodepth=16` |
| soak | 90% of remaining time | 128 KiB `randrw`, 30% writes, `iodepth=16` |
| burst | 10% of remaining time | 64 KiB `randwrite`, `iodepth=32` |

Total default duration is 25200s (7h). fio uses `libaio`, `direct=1`,
`time_based=1`, and one file per job.

## Safety and guardrails

- Must run as root.
- Refuses to start if any thermal zone is above 60°C, even when `--temp-abort` is higher.
- Requires `fio`; warns if `nvme-cli` is missing.
- Creates the `archtitan.slice` cgroup tree and enables `cpu`, `io`, `memory`, and `pids` delegation if the host does not already have them.
- Refuses a target that is not a directory on an NVMe-mounted filesystem.
- Checks free space before allocating files.
- Samples every 10s: thermal zones, NVMe SMART temperature/critical warning,
  PSI CPU/memory/I/O, `/proc/diskstats`, cgroup slice populations, and THM
  telemetry.
- Aborts on thermal limit, NVMe SMART critical warning, NVMe SMART temperature
  at/above the limit, latency-slice `cpu.max`/`cpu.idle` changes, `io.max`
  appearing on protected/active/latency slices, or a non-empty frozen slice.
- Forces THM telemetry to the run evidence directory, but does **not** set
  `THM_ALLOW_DESTRUCTIVE_RECLAIM` or `THM_ALLOW_IO_MAX`; those stay unset for
  this run.
- Starts its own daemon only if no `titan-hwm-daemon` is already running.
- Stops fio, sampler, and its own daemon on exit; removes fio files unless
  `--keep-files`.

## Validated 1-hour run (2026-12-02)

Run `20261202T153141Z` completed with `fio_rc=0` and `abort_reason=none`.

| Metric | Value |
|---|---|
| Duration | 3600 s requested / 3593 s sampled |
| Phases | 60 s warmup, 3186 s soak, 354 s burst |
| fio writes | 281.25 GiB |
| fio reads | 248.91 GiB |
| Observed disk writes | 281.26 GiB |
| Observed disk reads | 249.12 GiB |
| Host thermal-zone maximum | 41.0°C |
| NVMe composite maximum | 66°C (59°C at end) |
| NVMe critical warning | 0 before and after |
| NVMe percentage used | 6% before and after |
| CPU PSI `some` maximum | 9.66 |
| I/O PSI `some` maximum | 2.27 |
| Memory PSI `some` maximum | 0.00 |
| THM pressure | `NORMAL` for CPU, memory, and I/O |

The latency slice stayed at `cpu.max=max 100000` / `cpu.idle=0`. No `io.max`
appeared on protected, active, latency, background, or throttled slices. The
frozen slice remained empty. Destructive reclaim and `io.max` stayed disabled.

The drive used the cooling pad and a 12-hour cool-down. The 80°C abort
threshold was not approached. Full details are in
`docs/benchmark-results/2026-12-02-v3.11-host-nvme-1h-soak.md`.

## Evidence

Each run writes `/tmp/opencode/thm-nvme-soak/<run_id>/`:

- `summary.txt` — result, fio totals, thermal/NVMe extrema, abort reason.
- `samples.csv` — 10s timeline of pressure, thermals, diskstats, cgroups, telemetry.
- `cgroup-guardrails.txt` — before/after cgroup state.
- `pressure.txt` — before/after PSI and thermal zone values.
- `nvme-smart.txt` — before/after `nvme smart-log`.
- `telemetry.json` — daemon telemetry.
- `daemon.log` — daemon stdout/stderr.
- `fio-warmup.fio`, `fio-soak.fio`, `fio-burst.fio` — generated job files.
- `fio-*.json`, `fio-*.log` — fio outputs.

## Validation performed

- `bash -n titan-hwm-v3/benchmarks/thm_nvme_soak.sh` passed.
- `--help` output verified.
- Dry-run passed after the harness fixes.
- A 5-minute 200 MiB/s probe completed without a thermal abort.
- A 1-hour 150 MiB/s run aborted at 2649s at 80°C (388.27 GiB write /
  379.13 GiB read; host max 59°C).
- A 1-hour 100 MiB/s run aborted at 3295s at 80°C (322.25 GiB write /
  311.16 GiB read; host max 65°C).
- The validated 1-hour 80 MiB/s per-direction run passed with a 66°C NVMe
  maximum and no guardrail violations.

## What this proves / does not prove

Proves: THM stays alive under a sustained host-NVMe mixed/random workload,
telemetry remains available, guardrails hold, no forbidden
`io.max`/latency/frozen writes occur, and the drive does not thermally or
SMART-abort at 80 MiB/s per direction on this host with active cooling.

Does not prove: a full 7-hour run on this host, Hyprland latency p99/wake-up
behavior on real render workloads, a host I/O-priority A/B with contending
foreground work, `io.max` opt-in behavior (kept off here), or GPU behavior
(GPU remains out of scope).

## Optimization policy

Use the 10s `samples.csv` timeline and fio totals as the host baseline before
changing policy. Tune one variable at a time and re-run a short A/B before
attempting another long soak. Do not treat the 1-hour PASS as evidence that a
7-hour run will pass on a hotter host.

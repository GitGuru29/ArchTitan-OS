# THM 7h NVMe heavy-duty soak harness

`benchmarks/thm_nvme_soak.sh` is a long-duration real-enforcement soak for the
THM daemon plus file-based NVMe I/O pressure. It is **prepared but not yet run**
as of 2026-11-30: `fio` and `nvme-cli` are not installed on the dev machine, and
the package install was blocked by `sudo: a password is required`.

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

Install tools first:

```bash
sudo pacman -S --needed fio nvme-cli
```

Start with a cool machine. The harness aborts immediately if any thermal zone
is already above the configured start threshold via its normal checks, and
monitors thermal zones, NVMe SMART temperature, and SMART critical warnings
throughout the run.

## Usage

Rehearsal (30s, 2 GiB, 2 jobs, no endurance confirmation):

```bash
cd /home/msfvenom/custom-os-build-io
sudo ./titan-hwm-v3/benchmarks/thm_nvme_soak.sh --dry-run
```

Real 7h heavy-duty run on the host NVMe:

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
- `--rate-mib N` — optional fio per-job rate cap in MiB/s; useful on thermally constrained hosts.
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
- No runtime dry-run was possible: `fio` is missing and the package install is
  blocked by missing sudo password in this session.

## What this proves / does not prove

Proves: THM stays alive under long mixed/random NVMe pressure, guardrails hold,
no forbidden `io.max`/latency/frozen writes occur, I/O pressure is reflected in
telemetry, and the drive does not thermally or SMART-abort under the chosen
threshold.

Does not prove: Hyprland latency p99/wake-up behavior on real render workloads,
full compile throughput under I/O pressure, `io.max` opt-in behavior (kept off
here), or GPU behavior (GPU remains out of scope).

## Optimization policy

Do not optimize before this soak. The physical 60-tick run had no errors, no
guardrail violations, clean exit, and only benign spoof-rejection log noise.
Use the 10s `samples.csv` timeline and fio totals to identify a real bottleneck
first; then tune one variable at a time and re-run a short A/B before another
7h soak.

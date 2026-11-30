# THM live USB real-enforcement run

This kit is the live counterpart to the keybinding/Hyprland probe scripts: it
produces an auditable bundle instead of relying on visual inspection.

## 1. Prepare on the development machine

```bash
cd /home/msfvenom/custom-os-build-io
./scripts/thm-live-usb-prepare.sh /run/media/$USER/THM-LIVE
```

The default target is `/tmp/thm-live-stage`. The target must be a writable
directory, such as a Ventoy data partition or a second USB stick. A plain
`dd`-written ISO is read-only and cannot hold the bundle.

The script builds `titan-hwm-daemon` from the current checkout and creates:

```text
thm-live-run/
  titan-hwm-daemon
  titan-hwm
  thm-live-usb-run.sh
  VERSION.txt
  README.txt
  LIVE_USB_REAL_RUN.md
```

`VERSION.txt` records the git commit, build time, and SHA-256 hashes.

## 2. Boot from the pen

1. Boot the ArchTitan live ISO from the pen.
2. Open a terminal as root (`sudo -i` if needed).
3. Mount the writable artifact USB if it was not auto-mounted.
4. Run the bundled script:

```bash
cd /path/to/thm-live-run
./thm-live-usb-run.sh --ticks 60
```

Rehearsal without enforcement writes:

```bash
./thm-live-usb-run.sh --dry-run --ticks 20
```

For a rehearsal on a machine without a writable `archtitan.slice`, add
`--skip-cgroups`; it is rejected unless `--dry-run` is also present.

## 3. What the live script does

- Requires root.
- Forces `THM_ALLOW_DESTRUCTIVE_RECLAIM` and `THM_ALLOW_IO_MAX` unset.
- Refuses to continue if any thermal zone is above 60°C.
- Requires cgroup v2 with `cpu`, `memory`, `io`, and `pids` controllers; both
  `cgroup2` and the `cgroup2fs` spelling emitted by the current archiso kernel
  are accepted.
- Starts `archtitan.slice` via systemd if present; otherwise creates a disposable
  hierarchy with the expected sub-slices.
- Verifies that `archtitan-latency.slice` has no `cpu.max` cap and no `cpu.idle`.
- Verifies that protected, active, and latency slices have no active `io.max`.
- Starts four controlled CPU burners as uid-1000 session roots via `setpriv`
  (falling back to `runuser`, then plain `setsid` `sh`). This is what lets the
  headless observation path admit them as workloads without Hyprland.
- Runs `titan-hwm-daemon --ticks 60` with **no** `--dry-run` by default.
- Captures before/after cgroup state, PSI pressure, thermal state, daemon logs,
  and telemetry JSON.
- Kills each burner's own process group on exit via a trap, so wrapper processes
  cannot leave an orphan CPU hog.
- Writes `results/<utc-timestamp>/` and a sibling `evidence.tar.gz`, including
  `burners_ps.txt` and `burners_tree.txt` snapshots of the controlled load.

## 4. Evidence to send back

Copy these from the printed results directory:

- `summary.txt`
- `daemon.log`
- `telemetry.json`
- `cgroup-snapshots.txt`
- `pressure.txt`
- `burners_ps.txt` and `burners_tree.txt` (help explain observed workloads)
- `evidence.tar.gz`

Do not reboot before copying them; the live ISO discards the results directory.

## 5. Safety

- No GPU stress is performed.
- Destructive reclaim and `io.max` stay off.
- Only short-lived shell CPU burners are started.
- The script never writes host files outside the staged bundle, `/tmp`, and the
  disposable cgroup hierarchy.
- If the script reports a guardrail failure, stop and paste the log; do not
  bypass the check.

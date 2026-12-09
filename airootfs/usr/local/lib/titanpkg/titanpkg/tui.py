"""Interactive Terminal UI (TUI) for titanpkg / tpac.

Zero-dependency stdlib ``curses`` application styled for ArchTitan OS.
Supports browsing packages, live search, inspecting metadata/files,
transaction audit history, doctor diagnostics, and running real ``tpac``
actions (install, upgrade, remove, rollback, sync, verify).
"""

from __future__ import annotations

import curses
import os
import subprocess
import sys
import textwrap
from collections.abc import Sequence
from dataclasses import dataclass
from typing import Any

from . import __version__
from .config import Config, Paths, RepoConfig
from .core.models import InstalledPackage
from .db import Database, load_db
from .repo import Keyring, MergedCatalog, RepoVersionRecord, load_catalog
from .transaction import AuditEntry, read_and_verify_audit_log, verify_installed
from .vercmp import vercmp

TABS = ("All", "Installed", "Upgradable", "History", "Doctor")


@dataclass(frozen=True)
class PackageRow:
    """Unified row representing an installed and/or repository package."""

    name: str
    installed: InstalledPackage | None
    latest: RepoVersionRecord | None
    versions: tuple[str, ...]
    protected: bool

    @property
    def status(self) -> str:
        if self.installed is not None and self.latest is not None:
            if vercmp(self.latest.version, self.installed.version) > 0:
                return "upgradable"
            return "installed"
        if self.installed is not None:
            return "local"
        return "available"

    @property
    def display_version(self) -> str:
        if self.status == "upgradable" and self.installed and self.latest:
            return f"{self.installed.version} -> {self.latest.version}"
        if self.installed is not None:
            return self.installed.version
        if self.latest is not None:
            return self.latest.version
        return "-"

    @property
    def description(self) -> str:
        if self.latest is not None and self.latest.metadata.description:
            return self.latest.metadata.description
        if self.installed is not None:
            return f"Installed locally ({self.installed.repo})"
        return ""

    @property
    def search_blob(self) -> str:
        parts = [self.name, self.description]
        if self.latest is not None:
            parts.extend(p.name for p in self.latest.metadata.provides)
        return " ".join(parts).lower()


def _fmt_size(num_bytes: int) -> str:
    if num_bytes <= 0:
        return "-"
    units = ("B", "KiB", "MiB", "GiB")
    val = float(num_bytes)
    for unit in units:
        if val < 1024.0 or unit == units[-1]:
            return f"{val:.1f} {unit}" if unit != "B" else f"{int(val)} B"
        val /= 1024.0
    return f"{num_bytes} B"


def _safe_addstr(
    win: Any, y: int, x: int, text: str, attr: int = 0, max_w: int | None = None
) -> None:
    h, w = win.getmaxyx()
    if y < 0 or y >= h or x >= w:
        return
    avail = w - x if max_w is None else min(max_w, w - x)
    if avail <= 0:
        return
    # Avoid writing to the bottom-right corner cell (raises curses.error)
    if y == h - 1 and x + avail >= w:
        avail = w - x - 1
    if avail <= 0:
        return
    clipped = text[:avail]
    try:
        win.addstr(y, x, clipped, attr)
    except curses.error:
        pass


def _draw_box(
    win: Any,
    y: int,
    x: int,
    h: int,
    w: int,
    title: str = "",
    border_attr: int = 0,
    title_attr: int = 0,
) -> None:
    if h < 2 or w < 4:
        return
    _safe_addstr(win, y, x, "╭" + "─" * (w - 2) + "╮", border_attr)
    for row in range(y + 1, y + h - 1):
        _safe_addstr(win, row, x, "│", border_attr)
        _safe_addstr(win, row, x + w - 1, "│", border_attr)
    _safe_addstr(win, y + h - 1, x, "╰" + "─" * (w - 2) + "╯", border_attr)
    if title and w > 6:
        label = f" {title} "
        _safe_addstr(win, y, x + 2, label[: w - 4], title_attr)


class TpacTui:
    """Interactive curses interface for titanpkg / tpac."""

    def __init__(
        self,
        paths: Paths,
        config: Config,
        repos: Sequence[RepoConfig],
        *,
        config_override: str | None = None,
    ) -> None:
        self.paths = paths
        self.config = config
        self.repos = tuple(repos)
        self.config_override = config_override

        self.db: Database = load_db(paths, default_arch=config.arch)
        self.catalog: MergedCatalog = MergedCatalog()
        self.rows: list[PackageRow] = []
        self.history_entries: list[AuditEntry] = []
        self.audit_tamper: list[str] = []
        self.doctor_lines: list[tuple[str, str]] = []

        self.tab_idx = 0
        self.selected_idx = 0
        self.list_scroll = 0
        self.detail_scroll = 0
        self.show_files = False
        self.show_help = False
        self.search_mode = False
        self.search_query = ""
        self.status_msg = "Ready · Press ? for help · s to sync repo"
        self.status_is_err = False

        self.reload_state()

    def reload_state(self) -> None:
        self.db = load_db(self.paths, default_arch=self.config.arch)
        try:
            self.catalog = load_catalog(self.paths, self.repos)
        except Exception as exc:
            self.catalog = MergedCatalog()
            self.status_msg = f"Catalog notice: {exc}"
            self.status_is_err = True

        names = sorted(set(self.db.packages.keys()) | set(self.catalog.packages.keys()))
        protected_set = set(self.config.protected_packages)
        rows: list[PackageRow] = []
        for name in names:
            inst = self.db.packages.get(name)
            series = self.catalog.get_series(name)
            latest = series.get_latest() if series is not None else None
            vers = tuple(reversed(series.sorted_versions())) if series is not None else ()
            rows.append(
                PackageRow(
                    name=name,
                    installed=inst,
                    latest=latest,
                    versions=vers,
                    protected=(name in protected_set),
                )
            )
        self.rows = rows

        entries, tamper = read_and_verify_audit_log(self.paths.log_file)
        self.history_entries = list(reversed(entries))
        self.audit_tamper = tamper
        self._refresh_doctor()

    def _refresh_doctor(self) -> None:
        kr = Keyring(self.paths)
        has_keys = kr.has_keys()
        verify_issues = verify_installed(self.db, self.config)
        hard_verify = [i for i in verify_issues if i.issue != "modified_backup"]
        lines: list[tuple[str, str]] = [
            ("Root directory", str(self.paths.root)),
            ("Signature policy", self.config.siglevel),
            ("Installed packages", str(len(self.db.packages))),
            ("Available in cache", str(len(self.catalog.packages))),
            ("Enabled repos", ", ".join(r.name for r in self.repos) or "none"),
            ("Trusted GPG keys", "present" if has_keys else "missing (/etc/titanpkg/trusted.gpg)"),
            (
                "Audit log chain",
                "INTACT" if not self.audit_tamper else f"TAMPERED ({len(self.audit_tamper)})",
            ),
            (
                "Integrity check",
                "OK (all files verified)"
                if not hard_verify
                else f"{len(hard_verify)} issue(s) found",
            ),
        ]
        for r in self.repos:
            lines.append((f"Repo [{r.name}]", f"{r.server} (siglevel={r.siglevel})"))
        if not has_keys and self.config.siglevel == "required":
            lines.append(("Warning", "Import a GPG key with: sudo tpac key import <key.gpg>"))
        for err in self.audit_tamper[:6]:
            lines.append(("Audit Error", err))
        for issue in hard_verify[:10]:
            lines.append(("Integrity Issue", f"{issue.package}: /{issue.path} ({issue.issue})"))
        self.doctor_lines = lines

    def filtered_rows(self) -> list[PackageRow]:
        tab = TABS[self.tab_idx]
        if tab == "Installed":
            base = [r for r in self.rows if r.installed is not None]
        elif tab == "Upgradable":
            base = [r for r in self.rows if r.status == "upgradable"]
        else:
            base = self.rows

        q = self.search_query.strip().lower()
        if not q:
            return base
        return [r for r in base if q in r.search_blob]

    def _current_row(self, visible: Sequence[PackageRow]) -> PackageRow | None:
        if not visible:
            return None
        idx = max(0, min(self.selected_idx, len(visible) - 1))
        return visible[idx]

    def _build_cli_cmd(self, extra_args: Sequence[str], *, needs_root: bool) -> list[str]:
        cmd: list[str] = []
        is_system_root = str(self.paths.root) == "/"
        if needs_root and is_system_root and os.geteuid() != 0:
            cmd.append("sudo")
        cmd.extend([sys.executable, "-m", "titanpkg"])
        if not is_system_root:
            cmd.extend(["--root", str(self.paths.root)])
        if self.config_override:
            cmd.extend(["--config", self.config_override])
        cmd.extend(extra_args)
        return cmd

    def _run_external_action(
        self, stdscr: Any, title: str, extra_args: Sequence[str], *, needs_root: bool = True
    ) -> None:
        cmd = self._build_cli_cmd(extra_args, needs_root=needs_root)
        curses.def_prog_mode()
        curses.endwin()
        try:
            sys.stdout.write(f"\033[2J\033[H\033[1;36m━━━ TPAC · {title} ━━━\033[0m\n")
            sys.stdout.write(f"\033[90m$ {' '.join(cmd)}\033[0m\n\n")
            sys.stdout.flush()
            proc = subprocess.run(cmd, check=False)
            rc = proc.returncode
            color = "\033[1;32m" if rc == 0 else "\033[1;31m"
            sys.stdout.write(f"\n{color}[Exit {rc}]\033[0m Press Enter to return to tpac TUI...")
            sys.stdout.flush()
            try:
                input()
            except EOFError:
                pass
            self.status_msg = f"{title}: completed (exit {rc})"
            self.status_is_err = rc != 0
        finally:
            curses.reset_prog_mode()
            try:
                curses.curs_set(0)
            except curses.error:
                pass
            stdscr.keypad(True)
            stdscr.clear()
            stdscr.refresh()
            self.reload_state()

    def _init_colors(self) -> dict[str, int]:
        curses.start_color()
        curses.use_default_colors()
        # 1=cyan accent, 2=green installed, 3=yellow upgradable, 4=red/danger,
        # 5=violet/magenta, 6=dim muted, 7=selected bar, 8=header bar
        curses.init_pair(1, curses.COLOR_CYAN, -1)
        curses.init_pair(2, curses.COLOR_GREEN, -1)
        curses.init_pair(3, curses.COLOR_YELLOW, -1)
        curses.init_pair(4, curses.COLOR_RED, -1)
        curses.init_pair(5, curses.COLOR_MAGENTA, -1)
        curses.init_pair(6, curses.COLOR_WHITE, -1)
        curses.init_pair(7, curses.COLOR_BLACK, curses.COLOR_CYAN)
        curses.init_pair(8, curses.COLOR_WHITE, curses.COLOR_BLUE)
        return {
            "cyan": curses.color_pair(1) | curses.A_BOLD,
            "green": curses.color_pair(2) | curses.A_BOLD,
            "yellow": curses.color_pair(3) | curses.A_BOLD,
            "red": curses.color_pair(4) | curses.A_BOLD,
            "violet": curses.color_pair(5) | curses.A_BOLD,
            "dim": curses.color_pair(6) | curses.A_DIM,
            "normal": curses.color_pair(6),
            "bold": curses.color_pair(6) | curses.A_BOLD,
            "selected": curses.color_pair(7) | curses.A_BOLD,
            "header": curses.color_pair(8) | curses.A_BOLD,
        }

    def _render_header(self, stdscr: Any, c: dict[str, int], w: int) -> None:
        inst_cnt = sum(1 for r in self.rows if r.installed is not None)
        avail_cnt = len(self.catalog.packages)
        upg_cnt = sum(1 for r in self.rows if r.status == "upgradable")

        # Line 0: Brand & live counts
        _safe_addstr(stdscr, 0, 0, " " * w, c["header"])
        title = f" ◈ ARCHTITAN · TPAC v{__version__} "
        stats = f"Installed: {inst_cnt} · Repo: {avail_cnt} · Upgradable: {upg_cnt} "
        _safe_addstr(stdscr, 0, 0, title, c["header"])
        if w > len(title) + len(stats) + 2:
            _safe_addstr(stdscr, 0, w - len(stats), stats, c["header"])

        # Line 1: Tabs + Search box
        x = 1
        for idx, name in enumerate(TABS):
            badge = f" [{idx + 1}] {name} "
            attr = c["selected"] if idx == self.tab_idx else c["dim"]
            _safe_addstr(stdscr, 1, x, badge, attr)
            x += len(badge) + 1

        if self.tab_idx in (0, 1, 2):
            search_lbl = (
                f" / {self.search_query}_ "
                if self.search_mode
                else (f" / {self.search_query} " if self.search_query else " [/] Search ")
            )
            sx = max(x + 1, w - len(search_lbl) - 2)
            s_attr = c["cyan"] if self.search_mode else c["dim"]
            _safe_addstr(stdscr, 1, sx, search_lbl, s_attr)

    def _render_packages_view(
        self, stdscr: Any, c: dict[str, int], top: int, body_h: int, w: int
    ) -> None:
        visible = self.filtered_rows()
        if visible:
            self.selected_idx = max(0, min(self.selected_idx, len(visible) - 1))
        else:
            self.selected_idx = 0

        left_w = max(28, min(46, int(w * 0.42)))
        right_w = w - left_w
        inner_h = max(1, body_h - 2)

        # Keep scroll window anchored on selected_idx
        if self.selected_idx < self.list_scroll:
            self.list_scroll = self.selected_idx
        elif self.selected_idx >= self.list_scroll + inner_h:
            self.list_scroll = self.selected_idx - inner_h + 1

        tab_title = f"{TABS[self.tab_idx]} Packages ({len(visible)})"
        _draw_box(stdscr, top, 0, body_h, left_w, tab_title, c["dim"], c["cyan"])

        if not visible:
            msg = (
                "No packages match filter."
                if self.search_query
                else "No packages yet · Press [s] to sync repo."
            )
            _safe_addstr(stdscr, top + 2, 2, msg, c["dim"], left_w - 4)
        else:
            for row_i in range(inner_h):
                idx = self.list_scroll + row_i
                if idx >= len(visible):
                    break
                row = visible[idx]
                is_sel = idx == self.selected_idx
                y = top + 1 + row_i

                if row.status == "upgradable":
                    icon, icon_attr = "↑", c["yellow"]
                elif row.status in ("installed", "local"):
                    icon, icon_attr = "●", c["green"]
                else:
                    icon, icon_attr = "○", c["dim"]

                lock = "*" if row.protected else " "
                ver_short = row.display_version[:14]
                name_w = max(8, left_w - 4 - len(ver_short) - 4)
                line_text = f" {icon}{lock}{row.name:<{name_w}.{name_w}} {ver_short:>{len(ver_short)}} "
                if is_sel:
                    _safe_addstr(stdscr, y, 1, line_text.ljust(left_w - 2), c["selected"], left_w - 2)
                else:
                    _safe_addstr(stdscr, y, 2, icon, icon_attr, 1)
                    _safe_addstr(stdscr, y, 3, lock, c["violet"] if row.protected else c["dim"], 1)
                    _safe_addstr(stdscr, y, 4, row.name, c["bold"], name_w)
                    _safe_addstr(
                        stdscr,
                        y,
                        left_w - len(ver_short) - 2,
                        ver_short,
                        c["yellow"] if row.status == "upgradable" else c["dim"],
                        len(ver_short),
                    )

        # Right pane: Package Inspector
        sel_row = self._current_row(visible)
        inspector_title = (
            f"Files · {sel_row.name}"
            if (sel_row and self.show_files)
            else (f"Package · {sel_row.name}" if sel_row else "Package Inspector")
        )
        _draw_box(stdscr, top, left_w, body_h, right_w, inspector_title, c["dim"], c["violet"])

        if sel_row is None or right_w < 12:
            _safe_addstr(stdscr, top + 2, left_w + 2, "Select a package to inspect.", c["dim"])
            return

        detail_lines = self._build_detail_lines(sel_row, right_w - 4)
        max_scroll = max(0, len(detail_lines) - inner_h)
        self.detail_scroll = max(0, min(self.detail_scroll, max_scroll))

        for row_i in range(inner_h):
            di = self.detail_scroll + row_i
            if di >= len(detail_lines):
                break
            text, style_key = detail_lines[di]
            _safe_addstr(
                stdscr,
                top + 1 + row_i,
                left_w + 2,
                text,
                c.get(style_key, c["normal"]),
                right_w - 4,
            )

    def _build_detail_lines(self, row: PackageRow, width: int) -> list[tuple[str, str]]:
        lines: list[tuple[str, str]] = []
        status_map = {
            "upgradable": ("UPGRADABLE", "yellow"),
            "installed": ("INSTALLED", "green"),
            "local": ("INSTALLED (LOCAL)", "green"),
            "available": ("AVAILABLE", "cyan"),
        }
        st_lbl, st_style = status_map[row.status]
        prot = " · PROTECTED" if row.protected else ""
        lines.append((f"{row.name}   [{st_lbl}{prot}]", st_style))
        lines.append(("─" * min(width, 60), "dim"))

        if self.show_files:
            if row.installed is None:
                lines.append(("Not installed — install first to view owned files.", "dim"))
            elif not row.installed.files:
                lines.append(("No recorded files.", "dim"))
            else:
                lines.append((f"Owned files ({len(row.installed.files)}) — press [f] for info:", "cyan"))
                for fe in row.installed.files:
                    tag = f" -> {fe.target}" if fe.type == "symlink" and fe.target else ""
                    lines.append((f"  /{fe.path}{tag}", "normal"))
            return lines

        if row.description:
            for wrapped in textwrap.wrap(row.description, max(20, width)):
                lines.append((wrapped, "bold"))
            lines.append(("", "normal"))

        inst_v = row.installed.version if row.installed else "not installed"
        repo_v = row.latest.version if row.latest else "none in cache"
        lines.append((f"Installed Version : {inst_v}", "green" if row.installed else "dim"))
        lines.append((f"Latest Repo Ver   : {repo_v}", "yellow" if row.status == "upgradable" else "cyan"))
        if row.installed:
            lines.append((f"Install Reason    : {row.installed.reason}", "normal"))
            lines.append((f"Owned Files       : {len(row.installed.files)} (press [f] to view)", "normal"))
        if row.latest:
            meta = row.latest.metadata
            lines.append((f"Repository        : {row.latest.repo}", "normal"))
            lines.append((f"Download Size     : {_fmt_size(row.latest.package.size)}", "normal"))
            if meta.license:
                lines.append((f"License           : {', '.join(meta.license)}", "normal"))
            deps = ", ".join(str(d) for d in meta.depends) if meta.depends else "none"
            lines.append((f"Depends On        : {deps}", "normal"))
            provs = ", ".join(str(p) for p in meta.provides) if meta.provides else "none"
            lines.append((f"Provides          : {provs}", "normal"))
            if meta.conflicts:
                lines.append((f"Conflicts         : {', '.join(str(x) for x in meta.conflicts)}", "red"))
            if meta.url:
                lines.append((f"Upstream URL      : {meta.url}", "dim"))
        if row.versions:
            lines.append(("", "normal"))
            lines.append((f"Repo Versions     : {', '.join(row.versions[:8])}", "violet"))

        lines.append(("", "normal"))
        lines.append(("Actions:", "cyan"))
        if row.status == "upgradable":
            lines.append(("  [i] Upgrade package   [d] Remove   [b] Rollback   [f] Files", "dim"))
        elif row.installed:
            lines.append(("  [i] Reinstall   [d] Remove   [b] Rollback   [f] Files   [v] Verify", "dim"))
        else:
            lines.append(("  [i] Install package   [s] Sync repo   [u] Upgrade all", "dim"))
        return lines

    def _render_history_view(
        self, stdscr: Any, c: dict[str, int], top: int, body_h: int, w: int
    ) -> None:
        chain_badge = "CHAIN INTACT" if not self.audit_tamper else "CHAIN TAMPERED"
        title = f"Transaction Audit Log ({len(self.history_entries)} entries · {chain_badge})"
        _draw_box(
            stdscr,
            top,
            0,
            body_h,
            w,
            title,
            c["dim"],
            c["green"] if not self.audit_tamper else c["red"],
        )
        inner_h = max(1, body_h - 2)
        if not self.history_entries:
            _safe_addstr(stdscr, top + 2, 2, "No transaction history recorded yet.", c["dim"])
            return
        self.selected_idx = max(0, min(self.selected_idx, len(self.history_entries) - 1))
        if self.selected_idx < self.list_scroll:
            self.list_scroll = self.selected_idx
        elif self.selected_idx >= self.list_scroll + inner_h:
            self.list_scroll = self.selected_idx - inner_h + 1
        for i in range(inner_h):
            idx = self.list_scroll + i
            if idx >= len(self.history_entries):
                break
            e = self.history_entries[idx]
            line = f" {e.timestamp}  [{e.action:<9}]  {e.package:<22}  {e.detail}"
            attr = c["selected"] if idx == self.selected_idx else c["normal"]
            _safe_addstr(stdscr, top + 1 + i, 1, line, attr, w - 2)

    def _render_doctor_view(
        self, stdscr: Any, c: dict[str, int], top: int, body_h: int, w: int
    ) -> None:
        _draw_box(stdscr, top, 0, body_h, w, "TPAC Security & Health Diagnostics", c["dim"], c["cyan"])
        inner_h = max(1, body_h - 2)
        for i, (key, val) in enumerate(self.doctor_lines[:inner_h]):
            y = top + 1 + i
            k_attr = c["red"] if "Error" in key or "Issue" in key else (
                c["yellow"] if key == "Warning" else c["cyan"]
            )
            v_attr = c["green"] if val in ("present", "INTACT", "OK (all files verified)") else (
                c["yellow"] if "missing" in val else c["normal"]
            )
            _safe_addstr(stdscr, y, 3, f"{key:<20}: ", k_attr, 22)
            _safe_addstr(stdscr, y, 25, val, v_attr, w - 27)

    def _render_help_overlay(self, stdscr: Any, c: dict[str, int], h: int, w: int) -> None:
        box_w = min(64, w - 4)
        box_h = min(19, h - 4)
        if box_w < 30 or box_h < 10:
            return
        y0 = (h - box_h) // 2
        x0 = (w - box_w) // 2
        for r in range(y0, y0 + box_h):
            _safe_addstr(stdscr, r, x0, " " * box_w, c["normal"])
        _draw_box(stdscr, y0, x0, box_h, box_w, "TPAC TUI · Keybindings", c["cyan"], c["cyan"])
        help_rows = [
            ("↑ / ↓ or j / k", "Move selection"),
            ("PgUp / PgDn", "Scroll inspector pane"),
            ("1 – 5 or Tab", "Switch views (All / Installed / Upgradable / History / Doctor)"),
            ("/", "Live search packages (Esc clears)"),
            ("i or Enter", "Install / upgrade / reinstall selected package"),
            ("u", "Full system Titan upgrade (tpac -Syu)"),
            ("s", "Sync repository database (tpac -Sy)"),
            ("d or x", "Remove selected package (tpac -R)"),
            ("b", "Roll back selected package to previous version"),
            ("f", "Toggle package file manifest (-Ql)"),
            ("v", "Verify installed SHA-256 hashes (-Qk)"),
            ("r", "Refresh state"),
            ("? / q", "Toggle help / Quit"),
        ]
        for idx, (k, desc) in enumerate(help_rows[: box_h - 3]):
            _safe_addstr(stdscr, y0 + 1 + idx, x0 + 2, f"{k:<16}", c["violet"], 17)
            _safe_addstr(stdscr, y0 + 1 + idx, x0 + 19, desc, c["normal"], box_w - 21)

    def _render_footer(self, stdscr: Any, c: dict[str, int], h: int, w: int) -> None:
        # Status line
        s_attr = c["red"] if self.status_is_err else c["dim"]
        _safe_addstr(stdscr, h - 2, 1, self.status_msg, s_attr, w - 2)
        # Key hint bar
        keys = (
            " [i] Install  [u] Upgrade All  [s] Sync  [d] Remove  [b] Rollback  "
            "[f] Files  [v] Verify  [/] Search  [?] Help  [q] Quit "
        )
        _safe_addstr(stdscr, h - 1, 0, keys.ljust(w - 1), c["header"], w - 1)

    def run(self, stdscr: Any) -> int:
        try:
            curses.curs_set(0)
        except curses.error:
            pass
        stdscr.keypad(True)
        c = self._init_colors()

        while True:
            stdscr.erase()
            h, w = stdscr.getmaxyx()
            if h < 12 or w < 50:
                _safe_addstr(stdscr, 0, 0, "Terminal too small for tpac TUI (need >= 50x12).", c["red"])
                _safe_addstr(stdscr, 1, 0, "Press q to quit.", c["dim"])
                stdscr.refresh()
                ch = stdscr.getch()
                if ch in (ord("q"), ord("Q"), 27):
                    return 0
                continue

            self._render_header(stdscr, c, w)
            top = 2
            body_h = h - 4
            if self.tab_idx in (0, 1, 2):
                self._render_packages_view(stdscr, c, top, body_h, w)
            elif self.tab_idx == 3:
                self._render_history_view(stdscr, c, top, body_h, w)
            else:
                self._render_doctor_view(stdscr, c, top, body_h, w)

            self._render_footer(stdscr, c, h, w)
            if self.show_help:
                self._render_help_overlay(stdscr, c, h, w)

            stdscr.refresh()
            ch = stdscr.getch()

            if ch == curses.KEY_RESIZE:
                continue

            if self.show_help:
                if ch in (ord("?"), 27, ord("q"), ord("Q"), 10, 13):
                    self.show_help = False
                continue

            if self.search_mode:
                if ch == 27:  # Esc clears and exits search
                    self.search_query = ""
                    self.search_mode = False
                    self.selected_idx = 0
                    self.list_scroll = 0
                elif ch in (10, 13):  # Enter keeps filter
                    self.search_mode = False
                elif ch in (curses.KEY_BACKSPACE, 127, 8):
                    self.search_query = self.search_query[:-1]
                    self.selected_idx = 0
                    self.list_scroll = 0
                elif 32 <= ch <= 126:
                    self.search_query += chr(ch)
                    self.selected_idx = 0
                    self.list_scroll = 0
                continue

            if ch in (ord("q"), ord("Q")):
                return 0
            if ch == ord("?"):
                self.show_help = True
                continue
            if ch == ord("/"):
                if self.tab_idx not in (0, 1, 2):
                    self.tab_idx = 0
                self.search_mode = True
                continue
            if ch == 27 and self.search_query:
                self.search_query = ""
                self.selected_idx = 0
                self.list_scroll = 0
                continue
            if ch in (ord("1"), ord("2"), ord("3"), ord("4"), ord("5")):
                self.tab_idx = ch - ord("1")
                self.selected_idx = 0
                self.list_scroll = 0
                self.detail_scroll = 0
                continue
            if ch == 9:  # Tab
                self.tab_idx = (self.tab_idx + 1) % len(TABS)
                self.selected_idx = 0
                self.list_scroll = 0
                self.detail_scroll = 0
                continue
            if ch in (curses.KEY_DOWN, ord("j")):
                self.selected_idx += 1
                self.detail_scroll = 0
                continue
            if ch in (curses.KEY_UP, ord("k")):
                self.selected_idx = max(0, self.selected_idx - 1)
                self.detail_scroll = 0
                continue
            if ch == curses.KEY_NPAGE:
                self.detail_scroll += 5
                continue
            if ch == curses.KEY_PPAGE:
                self.detail_scroll = max(0, self.detail_scroll - 5)
                continue
            if ch == ord("f"):
                self.show_files = not self.show_files
                self.detail_scroll = 0
                continue
            if ch == ord("r"):
                self.reload_state()
                self.status_msg = "State reloaded."
                self.status_is_err = False
                continue
            if ch == ord("s"):
                self._run_external_action(stdscr, "Sync Repositories (-Sy)", ["-Sy"], needs_root=True)
                continue
            if ch == ord("u"):
                self._run_external_action(stdscr, "Upgrade All Subsystems (-Syu)", ["-Syu"], needs_root=True)
                continue
            if ch == ord("v"):
                self._run_external_action(stdscr, "Verify Installed Files (-Qk)", ["-Qk"], needs_root=False)
                continue

            if self.tab_idx in (0, 1, 2):
                sel = self._current_row(self.filtered_rows())
                if sel is None:
                    continue
                if ch in (ord("i"), 10, 13):
                    self._run_external_action(
                        stdscr,
                        f"Install / Upgrade {sel.name}",
                        ["-S", sel.name],
                        needs_root=True,
                    )
                elif ch in (ord("d"), ord("x")):
                    if sel.installed is None:
                        self.status_msg = f"{sel.name} is not installed."
                        self.status_is_err = True
                    elif sel.protected:
                        self.status_msg = f"{sel.name} is a protected ArchTitan core package."
                        self.status_is_err = True
                    else:
                        self._run_external_action(
                            stdscr,
                            f"Remove {sel.name}",
                            ["-R", sel.name],
                            needs_root=True,
                        )
                elif ch == ord("b"):
                    if sel.installed is None:
                        self.status_msg = f"{sel.name} is not installed."
                        self.status_is_err = True
                    else:
                        self._run_external_action(
                            stdscr,
                            f"Rollback {sel.name}",
                            ["rollback", sel.name],
                            needs_root=True,
                        )


def launch_tui(
    paths: Paths,
    config: Config,
    repos: Sequence[RepoConfig],
    *,
    config_override: str | None = None,
) -> int:
    """Entry point invoked by ``tpac tui`` / ``tpac-tui``."""
    if not sys.stdin.isatty() or not sys.stdout.isatty():
        sys.stderr.write("tpac tui: interactive terminal (TTY) required\n")
        return 2
    app = TpacTui(paths, config, repos, config_override=config_override)
    try:
        return int(curses.wrapper(app.run))
    except KeyboardInterrupt:
        return 0

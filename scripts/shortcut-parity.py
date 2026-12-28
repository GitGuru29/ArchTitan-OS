#!/usr/bin/env python3
"""ArchTitan OS single-source shortcut parity & syntax checker.

Validates that:
  1. Both Hyprland configs (`hyprland.lua` and `hyprland.conf`) define every
     canonical shortcut in `docs/shortcuts.json`, never bind bare Super, and
     agree with each other (plus `luac -p` syntax validity on `hyprland.lua`).
  2. `subsystems/titan-menu/data/menu.json` labels every mapped action with the
     matching canonical `menu_keys`.
  3. `subsystems/titan-tour` (`features.json`, `SpotlightScene.qml`,
     `FeaturePreview.qml`) matches the canonical Tour step chords.
  4. Shipped docs (`README.md`, `wiki/*.md`, `subsystems/*/README.md`) contain no
     known stale/contradicted shortcut claims.

Exit status: 0 when all checks pass, 1 on any divergence or syntax error.
"""
from __future__ import annotations

import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
SHORTCUTS_JSON = REPO / "docs/shortcuts.json"
HYPR_LUA = REPO / "airootfs/etc/skel/.config/hypr/hyprland.lua"
HYPR_CONF = REPO / "airootfs/etc/skel/.config/hypr/hyprland.conf"
MENU_JSON = REPO / "subsystems/titan-menu/data/menu.json"
TOUR_FEATURES = REPO / "subsystems/titan-tour/data/features.json"
TOUR_SPOTLIGHT_SCENE = REPO / "subsystems/titan-tour/qml/scenes/SpotlightScene.qml"
TOUR_PREVIEW = REPO / "subsystems/titan-tour/qml/components/FeaturePreview.qml"

MODS = {"SUPER", "SHIFT", "CTRL", "CONTROL", "ALT"}


def norm_mod(tok: str) -> str:
    t = tok.strip().upper()
    return "CTRL" if t == "CONTROL" else t


def norm_chord(raw: str) -> tuple[frozenset[str], str]:
    tokens = [t.strip() for t in re.split(r"[\s+,]+", raw.strip()) if t.strip()]
    if not tokens:
        return (frozenset(), "")
    mods: set[str] = set()
    key_tok = tokens[-1]
    for t in tokens[:-1]:
        u = norm_mod(t)
        if u in MODS:
            mods.add(u)
    return (frozenset(mods), key_tok.lower())


def expand_lua_expr(expr: str) -> str:
    text = expr.replace('mainMod .. "', '"SUPER')
    text = re.sub(r'\.\.\s*mainMod\s*\.\.', 'SUPER', text)
    text = text.replace('mainMod', '"SUPER"')
    text = re.sub(r'\.\.\s*key\b', ' .. "workspace_n"', text)
    text = text.replace('sandboxed .. "', '"titan-exec-hook')
    text = text.replace('fileManager', '"kitty -e ranger"')
    text = text.replace('terminal .. "', '"kitty')
    text = text.replace('terminal', '"kitty"')
    text = text.replace('browser', '"titan-browser-launch"')
    parts = re.findall(r'"([^"]*)"', text)
    return "".join(parts) if parts else text.strip()


def parse_lua_binds(path: Path) -> list[tuple[tuple[frozenset[str], str], str]]:
    binds: list[tuple[tuple[frozenset[str], str], str]] = []
    pat = re.compile(r"^\s*(?:superBind|hl\.bind)\(([^,]+),\s*(.+?)\s*(?:,\s*\{.*\})?\)\s*(?:--.*)?$")
    for line in path.read_text(encoding="utf-8").splitlines():
        m = pat.match(line)
        if not m:
            continue
        chord_expr, act_expr = m.group(1).strip(), m.group(2).strip()
        chord = norm_chord(expand_lua_expr(chord_expr))
        action = act_expr
        if "hl.dsp.exec_cmd(" in act_expr:
            inner = act_expr.split("hl.dsp.exec_cmd(", 1)[1].rsplit(")", 1)[0]
            action = "exec:" + expand_lua_expr(inner)
        elif "window.close" in act_expr:
            action = "action:window.close"
        elif "window.float" in act_expr:
            action = "action:window.float"
        elif "window.fullscreen" in act_expr:
            action = "action:window.maximize" if "maximized" in act_expr else "action:window.fullscreen"
        elif "togglesplit" in act_expr:
            action = "action:togglesplit"
        elif "toggle_special" in act_expr:
            action = "action:scratchpad"
        binds.append((chord, action))
    return binds


def parse_conf_binds(path: Path) -> list[tuple[tuple[frozenset[str], str], str]]:
    binds: list[tuple[tuple[frozenset[str], str], str]] = []
    pat = re.compile(r"^\s*bind[a-z]*\s*=\s*(.+?)(?<!\\)(?:\s+#.*)?$")
    for raw_line in path.read_text(encoding="utf-8").splitlines():
        line = raw_line.split(" #", 1)[0].strip() if not raw_line.strip().startswith("#") else ""
        if not line:
            continue
        m = pat.match(line)
        if not m:
            continue
        parts = [p.strip() for p in m.group(1).split(",", 3)]
        if len(parts) < 3:
            continue
        mod_part, key_part, disp = parts[0], parts[1], parts[2].lower()
        rest = parts[3] if len(parts) > 3 else ""
        mod_part = mod_part.replace("$mainMod", "SUPER")
        chord = norm_chord(f"{mod_part} {key_part}")
        if disp == "exec":
            cmd = (rest.replace("$terminal", "kitty")
                       .replace("$filemanager", "kitty -e ranger")
                       .replace("$browser", "titan-browser-launch")
                       .replace("$sandboxed", "titan-exec-hook"))
            action = "exec:" + cmd.strip()
        elif disp == "killactive":
            action = "action:window.close"
        elif disp == "togglefloating":
            action = "action:window.float"
        elif disp == "fullscreen":
            action = "action:window.maximize" if rest.strip() == "1" else "action:window.fullscreen"
        elif disp == "layoutmsg" and "togglesplit" in rest:
            action = "action:togglesplit"
        elif disp == "togglespecialworkspace":
            action = "action:scratchpad"
        else:
            action = f"disp:{disp}:{rest}"
        binds.append((chord, action))
    return binds


def check_target(binds: list[tuple[tuple[frozenset[str], str], str]],
                 spec: dict, fmt: str, errors: list[str]) -> None:
    by_chord = {c: a for c, a in binds}
    want_cmd = spec.get("command")
    want_act = spec.get("action")
    for raw_chord in spec["chords"]:
        nc = norm_chord(raw_chord)
        if nc not in by_chord:
            errors.append(f"{fmt}: missing chord '{raw_chord}' for '{spec['id']}'")
            continue
        got = by_chord[nc]
        if want_cmd and want_cmd not in got:
            errors.append(f"{fmt}: chord '{raw_chord}' maps to '{got}', expected '{want_cmd}'")
        if want_act and got != f"action:{want_act}":
            errors.append(f"{fmt}: chord '{raw_chord}' maps to '{got}', expected 'action:{want_act}'")


def collect_menu_nodes(node: dict, out: dict[str, dict]) -> None:
    if "id" in node:
        out[node["id"]] = node
    for child in node.get("children", []):
        collect_menu_nodes(child, out)


def main() -> int:
    errors: list[str] = []
    registry = json.loads(SHORTCUTS_JSON.read_text(encoding="utf-8"))
    shortcuts = registry["shortcuts"]

    # 1. Syntax check hyprland.lua with luac if available.
    luac = shutil.which("luac")
    if luac:
        res = subprocess.run([luac, "-p", str(HYPR_LUA)], capture_output=True, text=True)
        if res.returncode != 0:
            errors.append(f"luac -p failed on hyprland.lua: {res.stderr.strip()}")

    lua_binds = parse_lua_binds(HYPR_LUA)
    conf_binds = parse_conf_binds(HYPR_CONF)

    if registry.get("forbid_bare_super", True):
        for fmt, binds in (("hyprland.lua", lua_binds), ("hyprland.conf", conf_binds)):
            for (mods, key), act in binds:
                if not mods and key in ("super", "super_l", "super_r"):
                    errors.append(f"{fmt}: forbidden bare Super binding -> {act}")

    for spec in shortcuts:
        check_target(lua_binds, spec, "hyprland.lua", errors)
        check_target(conf_binds, spec, "hyprland.conf", errors)

    # Check Hyprland autostart spawns cliphist watchers cleanly when present.
    for fmt, path in (("hyprland.lua", HYPR_LUA), ("hyprland.conf", HYPR_CONF)):
        txt = path.read_text(encoding="utf-8")
        if "cliphist store" not in txt:
            errors.append(f"{fmt}: missing cliphist store autostart watcher for Super+V clipboard history")

    # 2. Validate menu.json keys against canonical menu_keys.
    menu_root = json.loads(MENU_JSON.read_text(encoding="utf-8"))
    menu_nodes: dict[str, dict] = {}
    for item in menu_root.get("items", []):
        collect_menu_nodes(item, menu_nodes)
    for spec in shortcuts:
        if "menu_keys" not in spec:
            continue
        for mid in spec.get("menu_ids", []):
            node = menu_nodes.get(mid)
            if not node:
                errors.append(f"menu.json: missing entry '{mid}' referenced by '{spec['id']}'")
                continue
            if node.get("keys") != spec["menu_keys"]:
                errors.append(f"menu.json: entry '{mid}' has keys={node.get('keys')!r}, expected {spec['menu_keys']!r}")

    # 3. Validate Titan Tour features.json & Spotlight QML scenes.
    features = json.loads(TOUR_FEATURES.read_text(encoding="utf-8"))
    steps = {s["id"]: s for s in features.get("steps", [])}
    for spec in shortcuts:
        step_id = spec.get("tour_step")
        if not step_id:
            continue
        step = steps.get(step_id)
        if not step:
            errors.append(f"features.json: missing step '{step_id}'")
            continue
        if step.get("shortcut") != spec["label"]:
            errors.append(f"features.json: step '{step_id}' has shortcut={step.get('shortcut')!r}, expected {spec['label']!r}")
    spot_body = steps.get("spotlight", {}).get("body", "")
    if "Tap Super " in spot_body:
        errors.append("features.json: spotlight step still instructs 'Tap Super'")

    scene_txt = TOUR_SPOTLIGHT_SCENE.read_text(encoding="utf-8")
    if 'shortcutText: "Super"' in scene_txt:
        errors.append("SpotlightScene.qml: shortcutText still says 'Super' instead of 'Super + Space'")
    preview_txt = TOUR_PREVIEW.read_text(encoding="utf-8")
    for stale in ('Single-tap Super', 'text: "Super"', 'key: "Super"', 'shortcutHint: "Super"'):
        if stale in preview_txt:
            errors.append(f"FeaturePreview.qml: stale bare-Super reference ({stale})")

    # 4. Guard docs against known contradictory legacy keybind descriptions.
    doc_bans = {
        "README.md": [
            r"<kbd>Super</kbd>\s*\*\(tap\)\*",
            r"`Super`\s*tap",
            r"Super \+ K`\s*/\s*`Super \+ Alt \+ Space",
            r"Super \+ P`\s*/\s*`Fn \+ P",
            r"<kbd>Super</kbd>\s*\+\s*<kbd>L</kbd>\s*\|\s*Lock",
            r"<kbd>Super</kbd>\s*\+\s*<kbd>Shift</kbd>\s*\+\s*<kbd>L</kbd>\s*\|\s*Suspend",
            r"\*\*3-Finger Horizontal\*\*",
        ],
        "wiki/Desktop-Environment.md": [
            r"<kbd>Super</kbd>\s*\*\(Single Tap\)\*",
            r"<kbd>Super</kbd>\s*\+\s*<kbd>Space</kbd>\s*/\s*<kbd>Super</kbd>\s*\+\s*<kbd>K</kbd>\s*\|\s*Open \*\*ArchTitan Menu\*\*",
            r"<kbd>Super</kbd>\s*\+\s*<kbd>P</kbd>\s*/\s*<kbd>Fn</kbd>\s*\+\s*<kbd>P</kbd>",
            r"<kbd>Super</kbd>\s*\+\s*<kbd>L</kbd>\s*\|\s*Lock screen",
            r"<kbd>Super</kbd>\s*\+\s*<kbd>J</kbd>\s*\|\s*Toggle split",
            r"\*\*3-Finger Horizontal Swipe\*\*",
        ],
        "wiki/Titan-Menu.md": [
            r"Triggered via \*\*<kbd>Super</kbd> \+ <kbd>Space</kbd>",
            r"<kbd>Super</kbd> \+ <kbd>Space</kbd> / <kbd>Super</kbd> \+ <kbd>K</kbd> \| Toggle Central Menu",
        ],
        "wiki/Installation-Guide.md": [
            r"`Super \+ L` does nothing",
        ],
        "wiki/ArchTitan-Settings.md": [
            r"`Super \+ P` / `Fn \+ P` hotkey",
            r"\(`Super \+ P`\)",
        ],
        "wiki/Architecture.md": [
            r"`Super\+L` noop",
        ],
        "subsystems/titan-menu/README.md": [
            r"accessible via \*\*<kbd>Super</kbd>\*\*",
        ],
        "subsystems/titan-spotlight/README.md": [
            r"single tap of the \*\*<kbd>Super</kbd>\*\*",
        ],
    }
    for rel, patterns in doc_bans.items():
        text = (REPO / rel).read_text(encoding="utf-8")
        for pat in patterns:
            if re.search(pat, text):
                errors.append(f"{rel}: stale shortcut description matches /{pat}/")

    print(f"shortcut-parity: {len(shortcuts)} canonical shortcuts, "
          f"{len(lua_binds)} lua binds, {len(conf_binds)} conf binds")
    if errors:
        for e in errors:
            print(f"  ✗ {e}")
        print(f"\n✗ {len(errors)} shortcut parity failure(s).")
        return 1
    print("✓ Hyprland (.lua & .conf), Menu, Tour, and Docs shortcuts are aligned")
    return 0


if __name__ == "__main__":
    sys.exit(main())


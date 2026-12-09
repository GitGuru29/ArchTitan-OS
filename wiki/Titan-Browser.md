<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# Titan Browser (Under Modification — Legacy Build Archived)

> **Status:** The legacy Qt6 WebEngine implementation of **TitanBrowser** (`titan-browser-source/` and its ISO binaries/`qt6-webengine` dependency) has been **archived** and removed from the active OS tree to make way for the next-generation first-party ArchTitan browser.

---

## Smart Browser Launcher (`Super + W`)

ArchTitan OS ships `/usr/local/bin/titan-browser-launch`, wired into Hyprland (<kbd>Super</kbd> + <kbd>W</kbd>), **Titan Menu**, and `titan-exec-hook`:

1. Launches `titan-browser` or `titanbrowser` automatically once the next-generation browser is installed (via `tpac` or local build).
2. Until installed, seamlessly falls back to the first available browser on your system (`firefox`, `chromium`, `google-chrome-stable`, `brave`, `vivaldi`, `librewolf`, `zen-browser`, or `xdg-open`), keeping sandbox protection via `titan-exec-hook`.
3. If no browser is installed yet, shows a desktop notification explaining how to install one via `tpac` or `pacman`.

---

## Accessing the Archived Legacy Source

The complete commit history and source tree of the legacy Qt6 WebEngine TitanBrowser are preserved permanently under the annotated Git tag **`archive/titan-browser`**:

```bash
git checkout archive/titan-browser

# Or inspect archived files without switching branches:
git ls-tree -r --name-only archive/titan-browser titan-browser-source
```

---

## Integration Notes

- Sandbox policy `/etc/titan-sandbox/policies/browser.toml` and `titan-exec-hook` browser mappings remain intact so the next-generation browser drops straight into **Titan Sandbox** isolation.
- Hyprland opacity rules (`browsers-opaque`) and **Titan Spotlight** web search automatically support `titan-browser` / `titanbrowser` when installed, falling back to `xdg-open` otherwise.

# TitanBrowser (Archived Legacy Qt6 WebEngine Build)

> **Status:** The legacy Qt6 WebEngine implementation of **TitanBrowser** (`titan-browser-source/` and its ISO binaries/`qt6-webengine` dependency) has been **archived** and removed from the active OS tree to make way for the next-generation first-party ArchTitan browser developed in a separate private repository.

## Accessing the Archived Source

The full commit history and source tree of the legacy Qt6 WebEngine TitanBrowser are preserved permanently under the annotated Git tag **`archive/titan-browser`**:

```bash
git checkout archive/titan-browser
# or inspect files without switching branches:
git ls-tree -r --name-only archive/titan-browser titan-browser-source
```

## Integration Notes

- Sandbox policy `/etc/titan-sandbox/policies/browser.toml` and `titan-exec-hook` browser mappings remain in place so the upcoming custom browser drops straight into Titan Sandbox isolation.
- Hyprland opacity rules (`browsers-opaque`) and Spotlight web search automatically support `titan-browser` / `titanbrowser` when installed, falling back to `xdg-open` otherwise.

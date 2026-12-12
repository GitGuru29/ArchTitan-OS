# ArchTitan OS Optional Wallpaper Packs (`tpac`)

Optional wallpaper packs live here **outside `airootfs/`** so they never bloat the ArchTitan ISO image, while `Titan-pm`'s CI workflow (`repo.yml`) automatically packages them into signed `.tpkg` archives downloadable via **`tpac`** / **`tpac-tui`**.

## Adding a New Wallpaper Pack (2 Steps)

1. **Add WebP-optimized images** under `wallpaper-packs/<pack>/usr/share/backgrounds/archtitan/`:
   - Prefer `.webp` (quality `88`–`90`) to keep downloads small (~500 KB–1.2 MB per 4K image) and decode fast.
   - Use a clean pack prefix in filenames (e.g. `cyber-01.webp`, `amoled-01.webp`) so packs never collide with `archtitan-wallpapers-core` or each other, and work identically across `titan-wallpaper-picker-ui`, `titan-wallpaper-picker`, and `archtitan-settings`.

   ```bash
   mkdir -p wallpaper-packs/cyber/usr/share/backgrounds/archtitan
   # Convert PNG/JPG to high-quality WebP (requires libwebp / cwebp):
   cwebp -q 89 input.png -o wallpaper-packs/cyber/usr/share/backgrounds/archtitan/cyber-01.webp
   ```

2. **Add a matching manifest** in `subsystems/titan-pm/packaging/manifests/archtitan-wallpapers-<pack>.json`:

   ```json
   {
     "name": "archtitan-wallpapers-cyber",
     "version": "1.0.0",
     "release": 1,
     "arch": "x86_64",
     "description": "ArchTitan OS Cyberpunk & Neon wallpaper pack",
     "url": "https://github.com/GitGuru29/ArchTitan-OS",
     "license": ["Apache-2.0"],
     "depends": [],
     "provides": ["archtitan-wallpapers-cyber"],
     "conflicts": [],
     "replaces": [],
     "backup": [],
     "setuid": [],
     "files": [
       "usr/share/backgrounds/archtitan"
     ]
   }
   ```

3. **Publish & install:**
   Trigger the **Build package repository** workflow in `GitGuru29/Titan-pm` (which automatically passes `--extra-root ArchTitan-OS/wallpaper-packs`). Users then install or remove packs anytime:

   ```bash
   sudo tpac -S archtitan-wallpapers-cyber
   sudo tpac -R archtitan-wallpapers-cyber
   ```

## Memory / RAM Footprint Guarantees (< 1 GB)
- Wallpapers on disk use **0 B RAM** until viewed.
- **ArchTitan Settings (`AppearancePage.qml`)** uses a virtualized horizontal `ListView` with `reuseItems: true`, `sourceSize: Qt.size(260, 168)`, and `cache: false` (~2 MB total image RAM even with 100+ 4K wallpapers installed).
- **Wallpaper Picker (`WallpaperPickerWindow.qml`)** uses a `PathView` limited to 9 active slices with `image://thumbs/` downscaling and a `960×540` uncached ambient backdrop.

-- ArchTitan Default Hyprland Config (Lua)
-- Requires Hyprland >= 0.55 (Lua config support).
-- If this file exists, Hyprland ignores hyprland.conf entirely.

-------------------
---- MONITORS ----
-------------------

hl.monitor({
    output   = "",
    mode     = "preferred",
    position = "auto",
    scale    = "1",
})

---------------------
---- MY PROGRAMS ----
---------------------

local terminal    = "kitty"
local menu        = "titan-menu --toggle"
local browser     = "titan-browser-launch"
local fileManager = terminal .. " -e ranger"

-- Sandbox exec wrapper
-- Routes all user app launches through titan-sandboxd policy resolution.
-- System daemons (autostart) are intentionally excluded -- they must not be boxed.
local sandboxed = "titan-exec-hook"

-----------------------
---- ENVIRONMENT ----
-----------------------

hl.env("XCURSOR_THEME", "Bibata-Modern-Classic")
hl.env("XCURSOR_SIZE", "24")
hl.env("HYPRCURSOR_THEME", "Bibata-Modern-Classic")
hl.env("HYPRCURSOR_SIZE", "24")
hl.env("QT_QPA_PLATFORMTHEME", "qt6ct:qt5ct")
hl.env("WLR_NO_HARDWARE_CURSORS", "1")
hl.env("WLR_RENDERER_ALLOW_SOFTWARE", "1")
hl.env("AQ_NO_MODIFIERS", "1")
hl.env("QSG_RENDER_LOOP", "basic")
hl.env("QML_DISABLE_DISK_CACHE", "1")
hl.env("MALLOC_ARENA_MAX", "2")
hl.env("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1")
hl.env("BROWSER", "titan-browser")

-------------------
---- AUTOSTART ----
-------------------

hl.on("hyprland.start", function()
    -- NOTE: hl.exec_cmd() is already asynchronous (fire-and-forget).
    -- There is no hl.spawn() in Hyprland's Lua API -- calling it throws
    -- "attempt to call a nil value" and aborts this whole handler.

    hl.exec_cmd("dbus-update-activation-environment --systemd WAYLAND_DISPLAY XDG_CURRENT_DESKTOP DISPLAY")
    hl.exec_cmd("systemctl --user import-environment WAYLAND_DISPLAY XDG_CURRENT_DESKTOP DISPLAY")
    hl.exec_cmd("hyprctl setcursor Bibata-Modern-Classic 24")
    hl.exec_cmd("systemctl --user restart xdg-desktop-portal-hyprland 2>/dev/null || true")
    -- titan-qs-start removed: native titan-shell panels handle overview/media
    hl.exec_cmd("titan-shell --daemon")
    hl.exec_cmd("titan-focus --daemon")
    hl.exec_cmd("bash -c 'sleep 1 && waybar'")
    hl.exec_cmd("titan-wallpaper-restore")
    hl.exec_cmd("bash -c 'command -v titan-theme >/dev/null && titan-theme glass --restore'")
    hl.exec_cmd("titan-hotzones")
    hl.exec_cmd("swayosd-server")
    hl.exec_cmd("bash -c 'command -v wl-paste >/dev/null && command -v cliphist >/dev/null && wl-paste --type text --watch cliphist store'")
    hl.exec_cmd("bash -c 'command -v wl-paste >/dev/null && command -v cliphist >/dev/null && wl-paste --type image --watch cliphist store'")
    hl.exec_cmd("bash -c 'sleep 1; pidof polkit-kde-authentication-agent-1 >/dev/null || QT_QPA_PLATFORM=wayland QT_QUICK_BACKEND=software MALLOC_ARENA_MAX=2 exec /usr/lib/polkit-kde-authentication-agent-1'")
    hl.exec_cmd("xdg-user-dirs-update")

    -- Disable screen timeout / DPMS blanking on live ISO
    -- No hypridle daemon is launched -- no idle daemon = no blanking
    -- Also explicitly kill any DPMS via wlopm on startup
    hl.exec_cmd("bash -c 'sleep 2; which wlopm >/dev/null 2>&1 && wlopm --on DP-1 --on HDMI-A-1 --on Virtual-1 || true'")
end)

---------------------------
---- KEYBINDINGS ----
---------------------------

local mainMod = "SUPER"

-- Bare Super is intentionally unbound. A release bind on SUPER_L fires on
-- every Super chord (including Super+M / Super+Tab) and used to stack
-- Spotlight on top of them, so Spotlight is now only reachable via
-- Super+Space below.
local function superBind(combo, action, opts)
    hl.bind(combo, function()
        if type(action) == "function" then
            action()
        else
            hl.dispatch(action)
        end
    end, opts)
end

-- Shell & Utilities (ArchTitan Central Command Palette & Spotlight)
-- Bind each action chord exactly ONCE. Hyprland resolves key names case-insensitively
-- and by keycode, so "space"/"Space" and "Tab"/"tab"/"ISO_Left_Tab" all match
-- the same physical key. Binding more than one variant runs the command twice
-- and `--toggle` closes the window it just opened.
superBind(mainMod .. " + Space", hl.dsp.exec_cmd("titan-spotlight --toggle"))  -- Super+Space: Titan Spotlight (only binding)
-- Super+Tab toggles the native titan-shell overview through the wrapper.
-- Keep exactly ONE bind here: a second direct titan-shell --workspace-hud bind
-- toggles the panel twice and makes the shortcut appear dead.
superBind(mainMod .. " + Tab", hl.dsp.exec_cmd("titan-workspace-hud --toggle"), { description = "Shell: Toggle overview" })
hl.bind(mainMod .. " + D", hl.dsp.window.fullscreen({ mode = "maximized", action = "toggle" }), { description = "Window: Maximize" })
superBind(mainMod .. " + slash", hl.dsp.exec_cmd("titan-menu --toggle"))        -- Help & Shortcuts Cheat Sheet (Super+/)
superBind(mainMod .. " + question", hl.dsp.exec_cmd("titan-menu --toggle"))     -- Super+?
superBind(mainMod .. " + backslash", hl.dsp.exec_cmd("titan-wallpaper-picker"))  -- Wallpaper Picker (Super+\)
superBind(mainMod .. " + bar", hl.dsp.exec_cmd("titan-wallpaper-picker"))
superBind(mainMod .. " + SHIFT + backslash", hl.dsp.exec_cmd("titan-wallpaper-picker"))  -- Wallpaper Picker (Super+|)
superBind(mainMod .. " + SHIFT + bar", hl.dsp.exec_cmd("titan-wallpaper-picker"))  -- Shift+\ produces the `bar` keysym on US layouts
superBind(mainMod .. " + SHIFT + S", hl.dsp.exec_cmd("titan-screenshot --area"))   -- Screen snip
superBind(mainMod .. " + CTRL + S", hl.dsp.exec_cmd("titan-screenshot --full"))    -- Fullscreen screenshot (one-shot)
hl.bind("Print", hl.dsp.exec_cmd("titan-screenshot --full"))                       -- Print: Fullscreen screenshot (one-shot)
hl.bind("SHIFT + Print", hl.dsp.exec_cmd("titan-screenshot --area"))               -- Shift+Print: Area snip
hl.bind("ALT + Print", hl.dsp.exec_cmd("titan-screenshot --window"))               -- Alt+Print: Active window
superBind(mainMod .. " + Print", hl.dsp.exec_cmd("titan-screenshot --full"))       -- Super+Print: Fullscreen screenshot (one-shot)
superBind(mainMod .. " + ALT + Print", hl.dsp.exec_cmd("titan-screenshot --window"))
superBind(mainMod .. " + N", hl.dsp.exec_cmd("titan-quicksettings --toggle"))  -- Quick Settings & Notification Center
superBind(mainMod .. " + SHIFT + D", hl.dsp.exec_cmd("titan-sysmon --toggle"))  -- System Monitor sidebar
superBind(mainMod .. " + V", hl.dsp.exec_cmd("titan-spotlight --clipboard"))    -- Clipboard history
superBind("CTRL + " .. mainMod .. " + Space", hl.dsp.exec_cmd("titan-theme next"))  -- Cycle desktop theme

-- Session & Power
superBind(mainMod .. " + Escape", hl.dsp.exec_cmd("titan-powermenu --toggle"))            -- Super+Escape: Power menu
hl.bind("CTRL + ALT + Delete", hl.dsp.exec_cmd("titan-powermenu --toggle"))             -- Ctrl+Alt+Del: Power menu fallback
superBind(mainMod .. " + ALT + L", hl.dsp.exec_cmd("pidof hyprlock || hyprlock || swaylock -f -c 0b0e14 || loginctl lock-session"))  -- Lock Screen
hl.bind("CTRL + ALT + L", hl.dsp.exec_cmd("pidof hyprlock || hyprlock || swaylock -f -c 0b0e14 || loginctl lock-session"))        -- Lock Screen fallback
superBind(mainMod .. " + ALT + SHIFT + L", hl.dsp.exec_cmd("systemctl suspend -i || loginctl suspend"))  -- Sleep
hl.bind("XF86Sleep", hl.dsp.exec_cmd(":"))  -- swallow sleep key on live ISO

-- THM (Titan Hardware Manager) -- discoverability
superBind(mainMod .. " + ALT + H", hl.dsp.exec_cmd(sandboxed .. " " .. terminal .. " -e sh -c 'clear; echo \"Titan Hardware Manager (THM) — Quick View\"; echo; titan-hwm status; echo; echo \"---\"; titan-hwm scan | tail -40; echo; echo \"Type q to close or run: titan-hwm help\"; read -r _'"))
superBind(mainMod .. " + SHIFT + T", hl.dsp.exec_cmd(sandboxed .. " " .. terminal .. " -e sh -c 'titan-hwm top 15; echo; echo \"Press Enter to close...\"; read -r _'"))

-- Apps
superBind(mainMod .. " + Return", hl.dsp.exec_cmd(sandboxed .. " " .. terminal))        -- Terminal
superBind(mainMod .. " + KP_Enter", hl.dsp.exec_cmd(sandboxed .. " " .. terminal))      -- Terminal (Keypad Enter)
superBind(mainMod .. " + T", hl.dsp.exec_cmd(sandboxed .. " " .. terminal))             -- Super+T: Terminal
superBind(mainMod .. " + E", hl.dsp.exec_cmd(sandboxed .. " " .. fileManager))          -- File manager
superBind(mainMod .. " + W", hl.dsp.exec_cmd(sandboxed .. " " .. browser))              -- Browser
superBind(mainMod .. " + B", hl.dsp.exec_cmd(sandboxed .. " " .. browser))              -- Super+B: Browser
superBind(mainMod .. " + C", hl.dsp.exec_cmd(sandboxed .. " code"))                     -- Code editor
superBind(mainMod .. " + X", hl.dsp.exec_cmd(sandboxed .. " " .. terminal .. " -e nano"))  -- Text editor
hl.bind("CTRL + " .. mainMod .. " + V", hl.dsp.exec_cmd(sandboxed .. " pavucontrol"))  -- Volume mixer
hl.bind("CTRL + SHIFT + Escape", hl.dsp.exec_cmd(sandboxed .. " " .. terminal .. " -e btop"))  -- Task manager
superBind(mainMod .. " + comma", hl.dsp.exec_cmd("archtitan-settings"))     -- Settings panel shortcut
superBind(mainMod .. " + I", hl.dsp.exec_cmd("bash -c 'if [ -d /run/archiso ]; then launch-installer; else archtitan-settings; fi'"))  -- Installer on Live ISO / Settings on Installed OS
superBind(mainMod .. " + F1", hl.dsp.exec_cmd("titan-tour --force"))  -- Interactive Virtual Tour

-- Window Management
superBind(mainMod .. " + Q", hl.dsp.window.close())                              -- Close
superBind(mainMod .. " + SHIFT + Q", hl.dsp.window.close())                      -- Close (Super+Shift+Q)
hl.bind("ALT + F4", hl.dsp.window.close())                                     -- Close (Alt+F4)
superBind(mainMod .. " + SHIFT + ALT + Q", hl.dsp.exec_cmd("hyprctl kill"))      -- Forcefully zap a window
superBind(mainMod .. " + SHIFT + Space", hl.dsp.window.float({ action = "toggle" }))  -- Super+Shift+Space: Float/Tile
superBind(mainMod .. " + ALT + Space", hl.dsp.window.float({ action = "toggle" }))    -- Super+Alt+Space: Float/Tile
superBind(mainMod .. " + F", hl.dsp.window.fullscreen({ mode = "fullscreen" }))    -- Fullscreen
superBind(mainMod .. " + SHIFT + F", hl.dsp.window.fullscreen({ mode = "maximized" })) -- Maximize (fullscreen with gaps)
superBind(mainMod .. " + ALT + F", hl.dsp.exec_cmd("titan-focus --toggle"))        -- Super+Alt+F: Toggle TitanFocus pill
superBind(mainMod .. " + P", hl.dsp.layout("togglesplit"))                        -- Super+P: Toggle dwindle split
superBind(mainMod .. " + SHIFT + P", hl.dsp.exec_cmd("titan-cycle-power"))        -- Super+Shift+P: Cycle power profile

-- Move Focus (Arrow keys & Vim H/J/K/L)
superBind(mainMod .. " + left",  hl.dsp.focus({ direction = "left" }))
superBind(mainMod .. " + right", hl.dsp.focus({ direction = "right" }))
superBind(mainMod .. " + up",    hl.dsp.focus({ direction = "up" }))
superBind(mainMod .. " + down",  hl.dsp.focus({ direction = "down" }))
superBind(mainMod .. " + H",     hl.dsp.focus({ direction = "left" }))
superBind(mainMod .. " + L",     hl.dsp.focus({ direction = "right" }))
superBind(mainMod .. " + K",     hl.dsp.focus({ direction = "up" }))
superBind(mainMod .. " + J",     hl.dsp.focus({ direction = "down" }))

-- Move Window (Arrow keys & Vim Shift+H/J/K/L)
superBind(mainMod .. " + SHIFT + left",  hl.dsp.window.move({ direction = "left" }))
superBind(mainMod .. " + SHIFT + right", hl.dsp.window.move({ direction = "right" }))
superBind(mainMod .. " + SHIFT + up",    hl.dsp.window.move({ direction = "up" }))
superBind(mainMod .. " + SHIFT + down",  hl.dsp.window.move({ direction = "down" }))
superBind(mainMod .. " + SHIFT + H",     hl.dsp.window.move({ direction = "left" }))
superBind(mainMod .. " + SHIFT + L",     hl.dsp.window.move({ direction = "right" }))
superBind(mainMod .. " + SHIFT + K",     hl.dsp.window.move({ direction = "up" }))
superBind(mainMod .. " + SHIFT + J",     hl.dsp.window.move({ direction = "down" }))

-- Workspaces (Super+1..9, 0 to switch, Super+Shift+1..9, 0 to move window)
for i = 1, 10 do
    local key = tostring(i % 10)
    superBind(mainMod .. " + " .. key, hl.dsp.focus({ workspace = tostring(i) }))
    superBind(mainMod .. " + SHIFT + " .. key, hl.dsp.window.move({ workspace = tostring(i) }))
end

-- Focus Workspace Left/Right
superBind("CTRL + " .. mainMod .. " + left",  hl.dsp.focus({ workspace = "e-1" }))
superBind("CTRL + " .. mainMod .. " + right", hl.dsp.focus({ workspace = "e+1" }))
superBind(mainMod .. " + Page_Down", hl.dsp.focus({ workspace = "e+1" }))
superBind(mainMod .. " + Page_Up",   hl.dsp.focus({ workspace = "e-1" }))
superBind(mainMod .. " + mouse_down", hl.dsp.focus({ workspace = "e+1" }))
superBind(mainMod .. " + mouse_up",   hl.dsp.focus({ workspace = "e-1" }))

-- Scratchpad
superBind(mainMod .. " + S", hl.dsp.workspace.toggle_special("magic"))
superBind(mainMod .. " + ALT + S", hl.dsp.window.move({ workspace = "special:magic" }))

-- Mouse bindings
hl.bind(mainMod .. " + mouse:272", hl.dsp.window.drag(), { mouse = true })
hl.bind(mainMod .. " + mouse:273", hl.dsp.window.resize(), { mouse = true })

-------------------
---- GESTURES ----
-------------------

-- Touchpad gestures (imported from host Arch/Hyprland setup, native engine).
-- 3-finger swipe -> move window, 3-finger pinch -> fullscreen.
-- 4-finger horizontal -> workspace prev/next (native 1:1 slide animation).
-- 4-finger up -> open native titan-shell workspace overview; 4-finger down -> close it.
--
-- workspace_swipe_use_r is kept: by default Hyprland resolves the neighbour
-- with "m+1"/"m-1" (open workspaces only, wrapping). Off an EMPTY workspace
-- m+1 wraps back to 1 so the swipe refuses (stuck on workspace 2); going back,
-- m-1 skipped destroyed empty workspaces (3 -> 1). "r+1"/"r-1" count empty
-- workspaces too, so the step is always +/-1 and create_new materialises it.
hl.gesture({ fingers = 3, direction = "swipe", action = "move" })
hl.gesture({ fingers = 3, direction = "pinch", action = "fullscreen" })
hl.gesture({ fingers = 4, direction = "horizontal", action = "workspace" })
hl.gesture({
    fingers = 4,
    direction = "up",
    action = function()
        hl.dispatch(hl.dsp.exec_cmd("titan-workspace-hud --open"))
    end
})
hl.gesture({
    fingers = 4,
    direction = "down",
    action = function()
        hl.dispatch(hl.dsp.exec_cmd("titan-workspace-hud --close"))
    end
})

hl.config({
    gestures = {
        workspace_swipe_distance = 700,
        workspace_swipe_cancel_ratio = 0.2,
        workspace_swipe_min_speed_to_force = 5,
        workspace_swipe_direction_lock = true,
        workspace_swipe_direction_lock_threshold = 10,
        workspace_swipe_create_new = true,
        workspace_swipe_use_r = true,
        workspace_swipe_forever = false,
    }
})

-----------------------
---- LOOK AND FEEL ----
-----------------------

hl.config({
    input = {
        kb_layout   = "us",
        follow_mouse = 1,
        sensitivity = 0,
        touchpad = {
            natural_scroll = true,
            tap_to_click  = true,
        },
    },

    cursor = {
        no_hardware_cursors = true,
        enable_hyprcursor   = true,
        sync_gsettings_theme = true,
    },

    general = {
        gaps_in     = 5,
        gaps_out    = 10,
        border_size = 2,
        col = {
            active_border   = { colors = { "rgba(00d2ffee)", "rgba(38bdf8ee)" }, angle = 45 },
            inactive_border = "rgba(1e263888)",
        },
        layout = "dwindle",

        -- Window snapping (Hyprland 0.57+). Combined with the 3-finger
        -- "move" gesture: drag a window toward an edge and it snaps/tiles
        -- into a left/right split, matching the host setup.
        snap = {
            enabled      = true,
            window_gap   = 4,
            monitor_gap  = 5,
            respect_gaps = true,
        },
    },

    -- Decoration -- blur, shadows, rounding
    decoration = {
        rounding = 12,

        blur = {
            enabled           = true,
            size              = 8,
            passes            = 3,
            new_optimizations = true,
            ignore_opacity    = true,
            noise             = 0.020,
            contrast          = 1.05,
            brightness        = 1.02,
            vibrancy          = 0.42,
            vibrancy_darkness = 0.12,
            popups            = true,
        },

        shadow = {
            enabled      = true,
            range        = 28,
            render_power = 4,
            offset       = { 0, 6 },
            color        = "rgba(0b0e14aa)",
        },

        dim_inactive   = true,
        dim_strength   = 0.05,

        active_opacity   = 0.98,
        inactive_opacity = 0.92,
    },

    -- Layout
    dwindle = {
        preserve_split = true,
        force_split    = 2,
    },

    -- Misc
    misc = {
        disable_hyprland_logo        = true,
        disable_splash_rendering     = true,
        animate_manual_resizes       = true,
        animate_mouse_windowdragging = true,
        key_press_enables_dpms       = true,
        mouse_move_enables_dpms      = true,
    },
})

---------------------------
---- ANIMATIONS ----
---------------------------

hl.curve("fluent_decel", { type = "bezier", points = { { 0.05, 0.9 }, { 0.1, 1.05 } } })
hl.curve("easeOutQuint", { type = "bezier", points = { { 0.23, 1 }, { 0.32, 1 } } })
hl.curve("easeInOutCubic", { type = "bezier", points = { { 0.65, 0 }, { 0.35, 1 } } })
hl.curve("overshot", { type = "bezier", points = { { 0.05, 0.9 }, { 0.1, 1.1 } } })
hl.curve("snappy", { type = "bezier", points = { { 0.1, 1 }, { 0.1, 1 } } })
hl.curve("smooth", { type = "bezier", points = { { 0.25, 1 }, { 0.5, 1 } } })
hl.curve("spring", { type = "bezier", points = { { 0.34, 1.3 }, { 0.64, 1 } } })

hl.config({ animations = { enabled = true } })

-- fluid and snappy animations
hl.animation({ leaf = "windows",          enabled = true, speed = 3.2, bezier = "fluent_decel", style = "popin 82%" })
hl.animation({ leaf = "windowsOut",       enabled = true, speed = 2.6, bezier = "easeInOutCubic", style = "popin 88%" })
hl.animation({ leaf = "windowsMove",      enabled = true, speed = 3.0, bezier = "fluent_decel" })
hl.animation({ leaf = "border",           enabled = true, speed = 5,   bezier = "easeOutQuint" })
hl.animation({ leaf = "borderangle",      enabled = true, speed = 30,  bezier = "default", style = "loop" })
hl.animation({ leaf = "fade",             enabled = true, speed = 3.0, bezier = "smooth" })
hl.animation({ leaf = "fadeDim",          enabled = true, speed = 3.5, bezier = "smooth" })
hl.animation({ leaf = "workspaces",       enabled = true, speed = 3.6, bezier = "fluent_decel", style = "slide" })
hl.animation({ leaf = "specialWorkspace", enabled = true, speed = 3.6, bezier = "fluent_decel", style = "slidevert" })
hl.animation({ leaf = "layers",           enabled = true, speed = 3.0, bezier = "fluent_decel", style = "popin 90%" })
hl.animation({ leaf = "layersIn",         enabled = true, speed = 2.8, bezier = "fluent_decel", style = "popin 90%" })
hl.animation({ leaf = "layersOut",        enabled = true, speed = 2.4, bezier = "easeInOutCubic", style = "popin 92%" })

---------------------------
---- WINDOW RULES ----
---------------------------

-- Float and center Calamares at a comfortable size
hl.window_rule({
    name    = "calamares-float-center",
    match   = { class = "^calamares$" },
    float   = true,
    size    = "980 640",
    center  = true,
    opacity = "1.0 1.0",
})

hl.window_rule({
    name    = "pavucontrol-float",
    match   = { class = "^pavucontrol$" },
    float   = true,
    size    = "720 500",
    center  = true,
})

hl.window_rule({
    name    = "archtitan-settings-float",
    match   = { class = "^archtitan-settings$" },
    float   = true,
    size    = "1060 680",
    center  = true,
    opacity = "1.0 override 1.0 override",
})

hl.window_rule({
    name    = "titan-wallpaper-picker",
    match   = { class = "^titan-wallpaper-picker(-ui)?$" },
    float   = true,
    center  = true,
    opacity = "1.0 1.0",
})

hl.window_rule({
    name    = "titan-tour-float",
    match   = { class = "^titan-tour$" },
    float   = true,
    size    = "1280 800",
    center  = true,
})

hl.window_rule({
    name    = "btop-float",
    match   = { class = "^kitty$", title = "^btop$" },
    float   = true,
    size    = "1020 660",
    center  = true,
})

-- ArchTitan Quick Settings Window Rules
hl.window_rule({
    name    = "titan-quicksettings",
    match   = { class = "^titan-quicksettings$" },
    float   = true,
    pin     = true,
    opacity = "1.0",
})

-- Terminal native Liquid Glass (Kitty handles background_opacity via titan-theme glass
-- so terminal fonts stay 100% opaque while the background reacts live)
hl.window_rule({
    name    = "kitty-native-glass",
    match   = { class = "^kitty$" },
    opacity = "1.0 override 1.0 override",
})

-- Exempt Browsers & IDEs from system-wide window transparency (always 100% opaque)
hl.window_rule({
    name    = "browsers-opaque",
    match   = { class = "^(?i)(firefox|firefox-developer-edition|google-chrome|chromium|brave-browser|zen|zen-browser|vivaldi-stable|microsoft-edge|titanbrowser|titan-browser|org\\.archtitan\\.TitanBrowser|org\\.qutebrowser\\.qutebrowser|librewolf|floorp|opera)$" },
    opacity = "1.0 override 1.0 override",
})

hl.window_rule({
    name    = "ides-opaque",
    match   = { class = "^(?i)(code|code-url-handler|code-oss|codium|vscodium|cursor|antigravity|antigravity-ide|jetbrains-.*|android-studio|zed|dev\\.zed\\.zed|sublime_text|neovide|qtcreator|emacs)$" },
    opacity = "1.0 override 1.0 override",
})

-------------------
---- LAYER RULES ----
-------------------

-- Frosted-glass surfaces. (On Hyprland >= 0.55 these live here, not in
-- hyprland.conf -- the .lua file supersedes .conf entirely.)
hl.layer_rule({ match = { namespace = "^waybar$" }, blur = true, ignore_alpha = 0.22 })
hl.layer_rule({ match = { namespace = "^titan-spotlight$" }, blur = true, ignore_alpha = 0.05 })
hl.layer_rule({ match = { namespace = "^titan-powermenu$" }, blur = true, ignore_alpha = 0 })
hl.layer_rule({ match = { namespace = "^swaync-control-center$" }, blur = true, ignore_alpha = 0 })
hl.layer_rule({ match = { namespace = "^swaync-notification-window$" }, blur = true, ignore_alpha = 0 })
hl.layer_rule({ match = { namespace = "^titan-quicksettings$" }, blur = true, ignore_alpha = 0.05 })
hl.layer_rule({ match = { namespace = "^titan-quicksettings-blur$" }, blur = true, ignore_alpha = 0.05 })
hl.layer_rule({ match = { namespace = "^titan-sysmon$" }, blur = true, ignore_alpha = 0.05 })
hl.layer_rule({ match = { namespace = "^titan-focus$" }, blur = true, ignore_alpha = 0.05 })
hl.layer_rule({ match = { namespace = "^titan-menu$" }, blur = true, ignore_alpha = 0 })
hl.layer_rule({ match = { namespace = "^titan-workspace-hud$" }, blur = true, ignore_alpha = 0 })
hl.layer_rule({ match = { namespace = "^swayosd$" }, blur = true, ignore_alpha = 0 })

-- Hot-zone / gesture OSD overlay. Full-screen and input-transparent; opacity is
-- animated inside the surface, so suppress the compositor's map/unmap fade.
hl.layer_rule({ name = "titan-zone-osd", match = { namespace = "^titan-zone-osd$" }, no_anim = true })

-- Quickshell Layer Rules (Matched to Host OS)

-- Super+M toggles the native titan-shell media HUD through the wrapper.
-- Keep exactly ONE bind here: a second direct titan-shell --media-toggle bind
-- toggles the panel twice and makes the shortcut appear dead.
superBind(mainMod .. " + M", hl.dsp.exec_cmd("titan-media-hud --toggle"), { description = "Shell: Toggle media controls" })
-- Media keys & shortcuts (Matched to Host OS)
hl.bind(mainMod .. " + ALT + P", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true, description = "Media: Play/pause media" })
hl.bind(mainMod .. " + SHIFT + N", hl.dsp.exec_cmd("playerctl next"), { locked = true, description = "Media: Next track" })
hl.bind(mainMod .. " + SHIFT + B", hl.dsp.exec_cmd("playerctl previous"), { locked = true, description = "Media: Previous track" })
hl.bind("XF86AudioPlay",         hl.dsp.exec_cmd("playerctl play-pause"))
hl.bind("XF86AudioNext",         hl.dsp.exec_cmd("playerctl next"))
hl.bind("XF86AudioPrev",         hl.dsp.exec_cmd("playerctl previous"))
hl.bind("XF86AudioRaiseVolume",  hl.dsp.exec_cmd("swayosd-client --output-volume raise"), { repeating = true })
hl.bind("XF86AudioLowerVolume",  hl.dsp.exec_cmd("swayosd-client --output-volume lower"), { repeating = true })
hl.bind("XF86AudioMute",         hl.dsp.exec_cmd("swayosd-client --output-volume mute-toggle"))
hl.bind("XF86AudioMicMute",      hl.dsp.exec_cmd("swayosd-client --input-volume mute-toggle"))
hl.bind("XF86MonBrightnessUp",   hl.dsp.exec_cmd("swayosd-client --brightness raise"), { repeating = true })
hl.bind("XF86MonBrightnessDown", hl.dsp.exec_cmd("swayosd-client --brightness lower"), { repeating = true })
hl.bind("Caps_Lock",             hl.dsp.exec_cmd("swayosd-client --caps-lock"))

-- VM / keyboard fallbacks without XF86 keys
hl.bind(mainMod .. " + F12",     hl.dsp.exec_cmd("swayosd-client --output-volume raise"), { repeating = true })
hl.bind(mainMod .. " + F11",     hl.dsp.exec_cmd("swayosd-client --output-volume lower"), { repeating = true })
hl.bind(mainMod .. " + F10",     hl.dsp.exec_cmd("swayosd-client --output-volume mute-toggle"))
hl.bind(mainMod .. " + F6",      hl.dsp.exec_cmd("swayosd-client --brightness raise"), { repeating = true })
hl.bind(mainMod .. " + F5",      hl.dsp.exec_cmd("swayosd-client --brightness lower"), { repeating = true })

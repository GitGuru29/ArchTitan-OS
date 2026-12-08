#!/usr/bin/env bash
# titan-cycle-power
# Cycles available profiles: Power Saver -> Balanced -> Performance -> Power Saver
# Talks to power-profiles-daemon via D-Bus Properties (org.freedesktop.UPower.PowerProfiles
# with legacy net.hadess.PowerProfiles & powerprofilesctl fallbacks).

set -u

get_current() {
    local cur=""
    cur=$(busctl get-property org.freedesktop.UPower.PowerProfiles \
        /org/freedesktop/UPower/PowerProfiles \
        org.freedesktop.UPower.PowerProfiles \
        ActiveProfile 2>/dev/null | awk -F'"' '{print $2}')

    if [[ -z "$cur" ]]; then
        cur=$(busctl get-property net.hadess.PowerProfiles \
            /net/hadess/PowerProfiles \
            net.hadess.PowerProfiles \
            ActiveProfile 2>/dev/null | awk -F'"' '{print $2}')
    fi

    if [[ -z "$cur" ]] && command -v powerprofilesctl >/dev/null 2>&1; then
        cur=$(powerprofilesctl get 2>/dev/null | tr -d '[:space:]')
    fi

    printf '%s' "$cur"
}

get_available() {
    local raw=""
    if command -v powerprofilesctl >/dev/null 2>&1; then
        raw=$(powerprofilesctl list 2>/dev/null || true)
    fi

    local profs=()
    for p in power-saver balanced performance; do
        if [[ -z "$raw" ]] || grep -qE "^[[:space:]*]*${p}:" <<<"$raw"; then
            profs+=("$p")
        fi
    done

    if [[ ${#profs[@]} -eq 0 ]]; then
        profs=(power-saver balanced performance)
    fi
    printf '%s\n' "${profs[@]}"
}

set_profile() {
    local target="$1"
    busctl set-property org.freedesktop.UPower.PowerProfiles \
        /org/freedesktop/UPower/PowerProfiles \
        org.freedesktop.UPower.PowerProfiles \
        ActiveProfile s "$target" 2>/dev/null && return 0

    busctl set-property net.hadess.PowerProfiles \
        /net/hadess/PowerProfiles \
        net.hadess.PowerProfiles \
        ActiveProfile s "$target" 2>/dev/null && return 0

    if command -v powerprofilesctl >/dev/null 2>&1; then
        powerprofilesctl set "$target" 2>/dev/null && return 0
    fi

    return 1
}

CURRENT="$(get_current)"
mapfile -t AVAILABLE < <(get_available)

NEXT="${AVAILABLE[0]}"
for i in "${!AVAILABLE[@]}"; do
    if [[ "${AVAILABLE[$i]}" == "$CURRENT" ]]; then
        NEXT="${AVAILABLE[$(( (i + 1) % ${#AVAILABLE[@]} ))]}"
        break
    fi
done

case "$NEXT" in
    "power-saver")
        LABEL="Power Saver"
        ICON="power-profile-power-saver"
        ;;
    "performance")
        LABEL="Performance"
        ICON="power-profile-performance"
        ;;
    *)
        LABEL="Balanced"
        ICON="power-profile-balanced"
        ;;
esac

if set_profile "$NEXT"; then
    notify-send -a "Power Manager" -i "$ICON" "Power Profile" "Switched to $LABEL" -t 2000 2>/dev/null || true
    exit 0
else
    notify-send -a "Power Manager" -u normal -i "dialog-warning" "Power Profile" \
        "Could not switch to $LABEL (power-profiles-daemon unavailable)" -t 3000 2>/dev/null || true
    exit 1
fi

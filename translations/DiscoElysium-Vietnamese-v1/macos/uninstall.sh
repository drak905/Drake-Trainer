#!/usr/bin/env bash
# Removes Disco Elysium macOS Vietnamese Pack and restores exact original UnityPlayer.dylib.
# Never touches GameAssembly.dylib (Trainer), Saves, or user drop-in custom .po files in Application Support.
set -euo pipefail

PROC_NAME="Disco Elysium"
MANIFEST_REL="Contents/Frameworks/.disco_vi_macos_manifest.txt"
MARKER="DVI-MAC-DYLIB-MARKER"

resolve_installed() {
    local p="$1"
    [ -n "$p" ] || return 1
    p="${p%\"}" ; p="${p#\"}" ; p="${p%\'}" ; p="${p#\'}" ; p="${p%/}"
    local cand
    for cand in "$p" "$p/disco.app" "$p/Disco Elysium.app"; do
        if [ -f "$cand/$MANIFEST_REL" ]; then
            printf '%s\n' "$cand"
            return 0
        fi
    done
    return 1
}

find_installed() {
    local jl="$HOME/Library/Application Support/com.epicgames.eglv2/installations.jsonl"
    if [ -f "$jl" ]; then
        local loc res
        while IFS= read -r loc; do
            if res="$(resolve_installed "$loc")"; then
                printf '%s\n' "$res"
                return 0
            fi
        done < <(grep -oE '"(dir|install_?[Ll]ocation|path)"[[:space:]]*:[[:space:]]*"[^"]+"' "$jl" 2>/dev/null | sed -E 's/^"[^"]+"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' || true)
    fi

    local dir sub res
    for dir in \
        "$HOME/Games/DiscoElysium" \
        "$HOME/Games" \
        "/Applications" \
        "$HOME/Applications" \
        "$HOME/Library/Application Support/Steam/steamapps/common"
    do
        [ -d "$dir" ] || continue
        if res="$(resolve_installed "$dir")"; then
            printf '%s\n' "$res"
            return 0
        fi
        for sub in "$dir"/*; do
            [ -d "$sub" ] || continue
            if res="$(resolve_installed "$sub")"; then
                printf '%s\n' "$res"
                return 0
            fi
        done
    done
    return 1
}

RAW_INPUT="${1:-}"
APP_DIR=""
if [ -n "$RAW_INPUT" ]; then
    APP_DIR="$(resolve_installed "$RAW_INPUT" || true)"
else
    APP_DIR="$(find_installed || true)"
fi

if [ -z "$APP_DIR" ]; then
    read -r -p "Paste the installed Disco Elysium (disco.app) path: " RAW_INPUT
    APP_DIR="$(resolve_installed "$RAW_INPUT" || true)"
fi

if [ -z "$APP_DIR" ] || [ ! -f "$APP_DIR/$MANIFEST_REL" ]; then
    echo "ERROR: No Vietnamese pack install manifest found - nothing to remove." >&2
    exit 1
fi

if pgrep -x "$PROC_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Disco Elysium first." >&2
    exit 1
fi

DST_UP="$APP_DIR/Contents/Frameworks/UnityPlayer.dylib"
ORIG_UP="$APP_DIR/Contents/Frameworks/UnityPlayer.dylib.orig"

if [ -f "$DST_UP" ]; then
    if LC_ALL=C grep -qa "$MARKER" "$DST_UP"; then
        if [ -f "$ORIG_UP" ]; then
            mv -f "$ORIG_UP" "$DST_UP"
            echo "Restored original UnityPlayer.dylib"
        else
            echo "WARNING: UnityPlayer.dylib.orig not found - leaving UnityPlayer.dylib in place." >&2
        fi
    else
        echo "WARNING: UnityPlayer.dylib is not the Vietnamese proxy - left in place." >&2
    fi
elif [ -f "$ORIG_UP" ]; then
    mv -f "$ORIG_UP" "$DST_UP"
    echo "Restored original UnityPlayer.dylib"
fi

rm -rf "$APP_DIR/Contents/Resources/Data/DiscoElysiumVI"
SUP="$HOME/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI"
SETTINGS_JSON="$HOME/Library/Application Support/com.zaumstudio.discoelysium/Settings/Settings.json"
if [ -f "$SETTINGS_JSON" ] && command -v python3 >/dev/null 2>&1; then
    python3 - "$SETTINGS_JSON" <<'PYEOF' || true
import json, sys
p = sys.argv[1]
try:
    with open(p, "r", encoding="utf-8") as f:
        data = json.load(f)
    lang = data.get("LANGUAGE")
    if isinstance(lang, dict):
        changed = False
        for k in ("Language", "SwitchableLanguage"):
            entry = lang.get(k)
            if isinstance(entry, dict) and isinstance(entry.get("intValue"), int) and entry["intValue"] >= 13:
                entry["intValue"] = 0
                changed = True
        if changed:
            with open(p, "w", encoding="utf-8") as f:
                json.dump(data, f, indent=4, ensure_ascii=False)
            print("Reset Settings.json language index (>= 13) back to 0 (English).")
except Exception:
    pass
PYEOF
fi
rm -f "$SUP/disco_vi.log" "$SUP/disco_vi.ini" "$SUP/disco_vi_selftest.json"
rm -f "$APP_DIR/$MANIFEST_REL"

echo "Vietnamese language pack cleanly removed from $APP_DIR. Saves, Trainer (if installed), and custom .po folder were preserved."

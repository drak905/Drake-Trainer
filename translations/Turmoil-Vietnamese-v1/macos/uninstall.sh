#!/usr/bin/env bash
# Removes everything install.sh added for the Turmoil Vietnamese pack and restores UnityPlayer.dylib.orig.
# Never touches libmonobdwgc-2.0.dylib or the Trainer files.
set -euo pipefail

BIN_NAME="Turmoil"
MANIFEST_NAME="Turmoil_Vietnamese_macOS_install_manifest.txt"
MARKER="TVI-MAC-DYLIB-MARKER"

resolve_installed_app() {
    local p="$1"
    [ -n "$p" ] || return 1
    if [ -f "$p/$MANIFEST_NAME" ]; then
        printf '%s\n' "$p"
        return 0
    fi
    if [ -f "$p/Turmoil.app/$MANIFEST_NAME" ]; then
        printf '%s\n' "$p/Turmoil.app"
        return 0
    fi
    return 1
}

find_installed() {
    local jl="$HOME/Library/Application Support/com.epicgames.eglv2/installations.jsonl"
    if [ -f "$jl" ]; then
        local loc
        while IFS= read -r loc; do
            resolve_installed_app "$loc" && return 0
        done < <(grep -oE '"(dir|install_?[Ll]ocation|path)"[[:space:]]*:[[:space:]]*"[^"]+"' "$jl" 2>/dev/null | sed -E 's/^"[^"]+"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' || true)
    fi

    local dir sub
    for dir in \
        "$HOME/Games" \
        "/Applications" \
        "$HOME/Applications" \
        "$HOME/Library/Application Support/Steam/steamapps/common"
    do
        [ -d "$dir" ] || continue
        resolve_installed_app "$dir" && return 0
        for sub in "$dir"/*; do
            [ -d "$sub" ] || continue
            resolve_installed_app "$sub" && return 0
        done
    done
    return 1
}

RAW_ARG="${1:-}"
if [ -z "$RAW_ARG" ]; then
    APP_DIR="$(find_installed || true)"
else
    RAW_ARG="${RAW_ARG%\"}"
    RAW_ARG="${RAW_ARG#\"}"
    RAW_ARG="${RAW_ARG%\'}"
    RAW_ARG="${RAW_ARG#\'}"
    RAW_ARG="${RAW_ARG%/}"
    APP_DIR="$(resolve_installed_app "$RAW_ARG" || true)"
fi
if [ -z "${APP_DIR:-}" ]; then
    read -r -p "Paste the installed Turmoil folder or Turmoil.app path: " RAW_ARG
    RAW_ARG="${RAW_ARG%\"}"
    RAW_ARG="${RAW_ARG#\"}"
    RAW_ARG="${RAW_ARG%\'}"
    RAW_ARG="${RAW_ARG#\'}"
    RAW_ARG="${RAW_ARG%/}"
    APP_DIR="$(resolve_installed_app "$RAW_ARG" || true)"
fi

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Turmoil first." >&2
    exit 1
fi

if [ -z "${APP_DIR:-}" ] || [ ! -f "$APP_DIR/$MANIFEST_NAME" ]; then
    echo "ERROR: No install manifest ($MANIFEST_NAME) found - nothing to remove." >&2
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

rm -rf "$APP_DIR/Contents/Frameworks/TurmoilVietnamese"
rm -rf "$HOME/Library/Application Support/com.Gamious.Turmoil/TurmoilVietnamese"
defaults delete com.Gamious.Turmoil TurmoilVI.Enabled >/dev/null 2>&1 || true
rm -f "$APP_DIR/$MANIFEST_NAME"
echo "Vietnamese pack removed from $APP_DIR."

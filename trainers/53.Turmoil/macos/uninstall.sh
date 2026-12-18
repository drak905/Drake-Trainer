#!/usr/bin/env bash
# Removes everything install.sh added to Turmoil and restores libmonobdwgc-2.0.dylib.orig.
# Never touches UnityPlayer.dylib (Vietnamese pack) or player saves.
set -euo pipefail

BIN_NAME="Turmoil"
MANIFEST_REL="Contents/Frameworks/.turmoil_trainer_macos_manifest.txt"
MARKER="TM-TRAINER-DYLIB-MARKER"

resolve_installed() {
    local p="$1"
    [ -n "$p" ] || return 1
    p="${p%\"}" ; p="${p#\"}" ; p="${p%\'}" ; p="${p#\'}" ; p="${p%/}"
    local cand
    for cand in "$p" "$p/Turmoil.app"; do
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
        "$HOME/Games/Turmoil" \
        "$HOME/Games/TurmoilJIZtC" \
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
GAME_DIR=""
if [ -n "$RAW_INPUT" ]; then
    GAME_DIR="$(resolve_installed "$RAW_INPUT" || true)"
else
    GAME_DIR="$(find_installed || true)"
fi

if [ -z "$GAME_DIR" ]; then
    read -r -p "Paste the installed Turmoil folder or Turmoil.app path: " RAW_INPUT
    GAME_DIR="$(resolve_installed "$RAW_INPUT" || true)"
fi

if [ -z "$GAME_DIR" ] || [ ! -f "$GAME_DIR/$MANIFEST_REL" ]; then
    echo "ERROR: No install manifest ($MANIFEST_REL) in '$RAW_INPUT' - nothing to remove." >&2
    exit 1
fi

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Turmoil first." >&2
    exit 1
fi

DST="$GAME_DIR/Contents/Frameworks/libmonobdwgc-2.0.dylib"
ORIG="$GAME_DIR/Contents/Frameworks/libmonobdwgc-2.0.dylib.orig"

if [ -f "$DST" ]; then
    if LC_ALL=C grep -qa "$MARKER" "$DST"; then
        if [ -f "$ORIG" ]; then
            mv -f "$ORIG" "$DST"
            echo "Restored original libmonobdwgc-2.0.dylib"
        else
            echo "WARNING: libmonobdwgc-2.0.dylib.orig not found - leaving libmonobdwgc-2.0.dylib in place." >&2
        fi
    else
        echo "WARNING: libmonobdwgc-2.0.dylib is not the trainer - left in place." >&2
    fi
elif [ -f "$ORIG" ]; then
    mv -f "$ORIG" "$DST"
    echo "Restored original libmonobdwgc-2.0.dylib"
fi

rm -rf \
    "$HOME/Library/Application Support/com.Gamious.Turmoil/TurmoilTrainer" \
    "$HOME/Library/Application Support/TurmoilTrainer"

rm -f "$GAME_DIR/$MANIFEST_REL"
echo "Trainer removed from $GAME_DIR. Saves and Vietnamese pack (if installed) were not touched."

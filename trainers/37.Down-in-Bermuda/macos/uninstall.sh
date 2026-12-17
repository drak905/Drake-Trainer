#!/usr/bin/env bash
# Removes everything install.sh added to Down in Bermuda and restores GameAssembly.dylib.orig.
set -euo pipefail

BIN_NAME="Down in Bermuda"
MANIFEST_NAME="DownInBermuda_Trainer_macOS_install_manifest.txt"
MARKER="BM-TRAINER-DYLIB-MARKER"

has_manifest() {
    local p="$1"
    [ -n "$p" ] && [ -f "$p/$MANIFEST_NAME" ]
}

find_installed() {
    local jl="$HOME/Library/Application Support/com.epicgames.eglv2/installations.jsonl"
    if [ -f "$jl" ]; then
        local loc
        while IFS= read -r loc; do
            if has_manifest "$loc"; then
                printf '%s\n' "$loc"
                return 0
            fi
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
        if has_manifest "$dir"; then
            printf '%s\n' "$dir"
            return 0
        fi
        for sub in "$dir"/*; do
            [ -d "$sub" ] || continue
            if has_manifest "$sub"; then
                printf '%s\n' "$sub"
                return 0
            fi
        done
    done
    return 1
}

GAME_DIR="${1:-}"
if [ -z "$GAME_DIR" ]; then
    GAME_DIR="$(find_installed || true)"
fi
if [ -z "$GAME_DIR" ]; then
    read -r -p "Paste the installed DownInBermuda folder: " GAME_DIR
fi

GAME_DIR="${GAME_DIR%\"}"
GAME_DIR="${GAME_DIR#\"}"
GAME_DIR="${GAME_DIR%\'}"
GAME_DIR="${GAME_DIR#\'}"
GAME_DIR="${GAME_DIR%/}"

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Down in Bermuda first." >&2
    exit 1
fi

MANIFEST="$GAME_DIR/$MANIFEST_NAME"
if [ ! -f "$MANIFEST" ]; then
    echo "ERROR: No install manifest ($MANIFEST_NAME) in '$GAME_DIR' - nothing to remove." >&2
    exit 1
fi

DST="$GAME_DIR/Contents/Frameworks/GameAssembly.dylib"
ORIG="$GAME_DIR/Contents/Frameworks/GameAssembly.dylib.orig"

if [ -f "$DST" ]; then
    if LC_ALL=C grep -qa "$MARKER" "$DST"; then
        if [ -f "$ORIG" ]; then
            mv -f "$ORIG" "$DST"
            echo "Restored original GameAssembly.dylib"
        else
            echo "WARNING: GameAssembly.dylib.orig not found - leaving GameAssembly.dylib in place." >&2
        fi
    else
        echo "WARNING: GameAssembly.dylib is not the trainer - left in place." >&2
    fi
elif [ -f "$ORIG" ]; then
    mv -f "$ORIG" "$DST"
    echo "Restored original GameAssembly.dylib"
fi

for f in \
    bermuda_trainer.log \
    bermuda_trainer.ini \
    bermuda_trainer_ui.ini \
    trainer_cmd.txt \
    trainer_menu_open.flag \
    trainer_dump.flag \
    bm_classdump.txt \
    bm_engine_dump.txt
do
    rm -f "$GAME_DIR/$f" "$HOME/Library/Application Support/DownInBermudaTrainer/$f"
done

rm -f "$MANIFEST"
echo "Trainer removed from $GAME_DIR. Saves were not touched."

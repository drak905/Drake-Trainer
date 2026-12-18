#!/usr/bin/env bash
# Removes everything install.sh added for the Agent A Vietnamese pack and restores UnityPlayer.dylib.orig.
# Never touches GameAssembly.dylib or the Trainer files.
set -euo pipefail

BIN_NAME="Agent A"
MANIFEST_NAME="AgentA_Vietnamese_macOS_install_manifest.txt"
MARKER="AVI-MAC-DYLIB-MARKER"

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
    read -r -p "Paste the installed AgentA folder: " GAME_DIR
fi

GAME_DIR="${GAME_DIR%\"}"
GAME_DIR="${GAME_DIR#\"}"
GAME_DIR="${GAME_DIR%\'}"
GAME_DIR="${GAME_DIR#\'}"
GAME_DIR="${GAME_DIR%/}"

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Agent A first." >&2
    exit 1
fi

MANIFEST="$GAME_DIR/$MANIFEST_NAME"
if [ ! -f "$MANIFEST" ]; then
    echo "ERROR: No install manifest ($MANIFEST_NAME) in '$GAME_DIR' - nothing to remove." >&2
    exit 1
fi

DST_UP="$GAME_DIR/Contents/Frameworks/UnityPlayer.dylib"
ORIG_UP="$GAME_DIR/Contents/Frameworks/UnityPlayer.dylib.orig"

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

rm -f "$GAME_DIR/AgentAVietnamese/strings_vi.tsv"
rmdir "$GAME_DIR/AgentAVietnamese" 2>/dev/null || true

for f in \
    agenta_vi.log \
    avi_status.txt \
    avi_dump.txt
do
    rm -f "$GAME_DIR/$f" "$HOME/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/AgentAVietnamese/$f"
done

rm -f "$MANIFEST"
echo "Vietnamese pack removed from $GAME_DIR. Portuguese (Brazil) is available again in Options > Language."

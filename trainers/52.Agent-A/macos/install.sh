#!/usr/bin/env bash
# Agent A: A Puzzle in Disguise - macOS Trainer v1.0 installer (GameAssembly.dylib proxy).
# Safe to re-run and coexists with UnityPlayer.dylib (Vietnamese pack) in any order.
# Usage: ./install.sh ["/Users/you/Games/AgentA"]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NAME="Agent A"
MANIFEST_REL="Contents/Frameworks/.agenta_trainer_macos_manifest.txt"
MARKER="AA-TRAINER-DYLIB-MARKER"
REF_HASH="58E19704C50B3A2A8268DDF5D576D6C7984CE36CA56F331F7FA84E327A6DFCC5"

resolve_game_dir() {
    local p="$1"
    [ -n "$p" ] || return 1
    p="${p%\"}" ; p="${p#\"}" ; p="${p%\'}" ; p="${p#\'}" ; p="${p%/}"
    local cand
    for cand in "$p" "$p/Agent A.app" "$p/AgentA.app"; do
        if [ -f "$cand/Contents/MacOS/$BIN_NAME" ] && \
           [ -f "$cand/Contents/Frameworks/GameAssembly.dylib" ] && \
           [ -d "$cand/Contents/Resources/Data" ]; then
            printf '%s\n' "$cand"
            return 0
        fi
    done
    return 1
}

is_our_dylib() {
    [ -f "$1" ] && LC_ALL=C grep -qa "$MARKER" "$1"
}

sha256_upper() {
    shasum -a 256 "$1" | awk '{print toupper($1)}'
}

find_game() {
    local jl="$HOME/Library/Application Support/com.epicgames.eglv2/installations.jsonl"
    if [ -f "$jl" ]; then
        local loc res
        while IFS= read -r loc; do
            if res="$(resolve_game_dir "$loc")"; then
                printf '%s\n' "$res"
                return 0
            fi
        done < <(grep -oE '"(dir|install_?[Ll]ocation|path)"[[:space:]]*:[[:space:]]*"[^"]+"' "$jl" 2>/dev/null | sed -E 's/^"[^"]+"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' || true)
    fi

    local man_dir item loc res
    for man_dir in "$HOME/Library/Application Support/Epic/EpicGamesLauncher/Data/Manifests" "/Users/Shared/Epic/EpicGamesLauncher/Data/Manifests"; do
        if [ -d "$man_dir" ]; then
            for item in "$man_dir"/*.item; do
                [ -f "$item" ] || continue
                loc="$(grep -oE '"InstallLocation"[[:space:]]*:[[:space:]]*"[^"]+"' "$item" 2>/dev/null | sed -E 's/^"InstallLocation"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' | head -n 1 || true)"
                if res="$(resolve_game_dir "$loc")"; then
                    printf '%s\n' "$res"
                    return 0
                fi
            done
        fi
    done

    local dir sub
    for dir in \
        "$HOME/Games/AgentA" \
        "$HOME/Games" \
        "/Applications" \
        "$HOME/Applications" \
        "$HOME/Library/Application Support/Steam/steamapps/common"
    do
        [ -d "$dir" ] || continue
        if res="$(resolve_game_dir "$dir")"; then
            printf '%s\n' "$res"
            return 0
        fi
        for sub in "$dir"/*; do
            [ -d "$sub" ] || continue
            if res="$(resolve_game_dir "$sub")"; then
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
    GAME_DIR="$(resolve_game_dir "$RAW_INPUT" || true)"
else
    GAME_DIR="$(find_game || true)"
fi

if [ -z "$GAME_DIR" ]; then
    read -r -p "Game folder not found automatically. Paste the AgentA folder path: " RAW_INPUT
    GAME_DIR="$(resolve_game_dir "$RAW_INPUT" || true)"
fi

if [ -z "$GAME_DIR" ]; then
    echo "ERROR: '$BIN_NAME' / 'GameAssembly.dylib' / 'Contents/Resources/Data' not found in '$RAW_INPUT'." >&2
    exit 1
fi

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Agent A first, then run the installer again." >&2
    exit 1
fi

OURS="$SCRIPT_DIR/payload/GameAssembly.dylib"
if [ ! -f "$OURS" ]; then
    echo "ERROR: payload/GameAssembly.dylib is missing - unzip the whole pack first." >&2
    exit 1
fi

OURS_HASH="$(sha256_upper "$OURS")"
SUMS="$SCRIPT_DIR/SHA256SUMS.txt"
if [ -f "$SUMS" ]; then
    EXPECTED="$(grep -E 'payload/GameAssembly\.dylib$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    if [ -n "$EXPECTED" ] && [ "$EXPECTED" != "$OURS_HASH" ]; then
        echo "ERROR: payload/GameAssembly.dylib does not match SHA256SUMS.txt - the download is damaged." >&2
        exit 1
    fi
fi

DST="$GAME_DIR/Contents/Frameworks/GameAssembly.dylib"
ORIG="$GAME_DIR/Contents/Frameworks/GameAssembly.dylib.orig"

if ! is_our_dylib "$DST"; then
    cp -pf "$DST" "$ORIG"
    echo "Backed up original GameAssembly.dylib -> GameAssembly.dylib.orig"
elif [ ! -f "$ORIG" ]; then
    echo "ERROR: $DST already looks like the trainer, but GameAssembly.dylib.orig is missing." >&2
    exit 1
fi

ORIG_HASH="$(sha256_upper "$ORIG")"
if [ "$ORIG_HASH" != "$REF_HASH" ]; then
    echo "WARNING: GameAssembly.dylib.orig differs from the tested build ($ORIG_HASH)." >&2
    echo "         The trainer finds every function by name and disables what it cannot find." >&2
fi

cp -f "$OURS" "$DST"
chmod 755 "$DST"
xattr -d com.apple.quarantine "$DST" 2>/dev/null || true

DST_HASH="$(sha256_upper "$DST")"
if [ "$DST_HASH" != "$OURS_HASH" ]; then
    echo "ERROR: Install verification failed (GameAssembly.dylib hash mismatch)." >&2
    exit 1
fi

printf 'Contents/Frameworks/GameAssembly.dylib\n' > "$GAME_DIR/$MANIFEST_REL"

echo ""
echo "Installed the Agent A macOS Trainer v1.0 into:"
echo "  $GAME_DIR"
echo "Start the game and press F9 (or Cmd+Shift+M / Insert) to open the trainer menu."
echo "F11 toggles menu language (Tieng Viet / English). F10 is reserved for the Vietnamese pack."
echo "IMPORTANT: Back up your save first:"
echo "  ~/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/"

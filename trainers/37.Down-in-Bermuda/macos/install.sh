#!/usr/bin/env bash
# Down in Bermuda - macOS Trainer v1.0 installer (GameAssembly.dylib proxy). Safe to re-run.
# Usage: ./install.sh ["/Users/you/Games/DownInBermuda"]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NAME="Down in Bermuda"
MANIFEST_NAME="DownInBermuda_Trainer_macOS_install_manifest.txt"
MARKER="BM-TRAINER-DYLIB-MARKER"
REF_HASH="AC9078A8D24484868A3A15A0CEB52E71DE156819D4629E69191F9F955314FE62"

test_game_dir() {
    local p="$1"
    [ -n "$p" ] && \
    [ -f "$p/Contents/MacOS/$BIN_NAME" ] && \
    [ -f "$p/Contents/Frameworks/GameAssembly.dylib" ] && \
    [ -d "$p/Contents/Resources/Data" ]
}

is_our_dylib() {
    local p="$1"
    [ -f "$p" ] && LC_ALL=C grep -qa "$MARKER" "$p"
}

sha256_upper() {
    shasum -a 256 "$1" | awk '{print toupper($1)}'
}

find_in_folder() {
    local root="$1"
    [ -d "$root" ] || return 1
    if test_game_dir "$root"; then
        printf '%s\n' "$root"
        return 0
    fi
    local sub
    for sub in "$root"/*; do
        [ -d "$sub" ] || continue
        if test_game_dir "$sub"; then
            printf '%s\n' "$sub"
            return 0
        fi
    done
    return 1
}

find_game() {
    local jl="$HOME/Library/Application Support/com.epicgames.eglv2/installations.jsonl"
    if [ -f "$jl" ]; then
        local loc
        while IFS= read -r loc; do
            if test_game_dir "$loc"; then
                printf '%s\n' "$loc"
                return 0
            fi
        done < <(grep -oE '"(dir|install_?[Ll]ocation|path)"[[:space:]]*:[[:space:]]*"[^"]+"' "$jl" 2>/dev/null | sed -E 's/^"[^"]+"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' || true)
    fi

    local man_dir
    for man_dir in "$HOME/Library/Application Support/Epic/EpicGamesLauncher/Data/Manifests" "/Users/Shared/Epic/EpicGamesLauncher/Data/Manifests"; do
        if [ -d "$man_dir" ]; then
            local item
            for item in "$man_dir"/*.item; do
                [ -f "$item" ] || continue
                local loc
                loc="$(grep -oE '"InstallLocation"[[:space:]]*:[[:space:]]*"[^"]+"' "$item" 2>/dev/null | sed -E 's/^"InstallLocation"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' | head -n 1 || true)"
                if test_game_dir "$loc"; then
                    printf '%s\n' "$loc"
                    return 0
                fi
            done
        fi
    done

    local dir
    for dir in \
        "$HOME/Games" \
        "/Applications" \
        "$HOME/Applications" \
        "$HOME/Library/Application Support/Steam/steamapps/common"
    do
        if find_in_folder "$dir"; then
            return 0
        fi
    done
    return 1
}

GAME_DIR="${1:-}"
if [ -z "$GAME_DIR" ]; then
    GAME_DIR="$(find_game || true)"
fi
if [ -z "$GAME_DIR" ]; then
    read -r -p "Game folder not found automatically. Paste the DownInBermuda path: " GAME_DIR
fi

GAME_DIR="${GAME_DIR%\"}"
GAME_DIR="${GAME_DIR#\"}"
GAME_DIR="${GAME_DIR%\'}"
GAME_DIR="${GAME_DIR#\'}"
GAME_DIR="${GAME_DIR%/}"

if ! test_game_dir "$GAME_DIR"; then
    echo "ERROR: '$BIN_NAME' / 'GameAssembly.dylib' / 'Contents/Resources/Data' not found in '$GAME_DIR'." >&2
    exit 1
fi

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Down in Bermuda first, then run the installer again." >&2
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

printf 'Contents/Frameworks/GameAssembly.dylib\n' > "$GAME_DIR/$MANIFEST_NAME"

echo ""
echo "Installed the Down in Bermuda macOS trainer into:"
echo "  $GAME_DIR"
echo "Start the game, load a save, and press F9 (or Cmd+Shift+M / Insert) to open the trainer menu."
echo "IMPORTANT: Back up your save first:"
echo "  ~/Library/Application Support/co.yakand.epic.downinbermuda/"

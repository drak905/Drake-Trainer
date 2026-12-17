#!/usr/bin/env bash
# Down in Bermuda - macOS Vietnamese Language Pack v1.0.0 installer (UnityPlayer.dylib proxy).
# Never touches GameAssembly.dylib / Trainer files, so Trainer and Vietnamese pack coexist in any order.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NAME="Down in Bermuda"
MANIFEST_NAME="DownInBermuda_Vietnamese_macOS_install_manifest.txt"
MARKER="BVI-MAC-DYLIB-MARKER"
REF_GA_HASH="AC9078A8D24484868A3A15A0CEB52E71DE156819D4629E69191F9F955314FE62"

test_game_dir() {
    local p="$1"
    [ -n "$p" ] && \
    [ -f "$p/Contents/MacOS/$BIN_NAME" ] && \
    [ -f "$p/Contents/Frameworks/UnityPlayer.dylib" ] && \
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
    echo "ERROR: '$BIN_NAME' / 'UnityPlayer.dylib' / 'Contents/Resources/Data' not found in '$GAME_DIR'." >&2
    exit 1
fi

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Down in Bermuda first, then run the installer again." >&2
    exit 1
fi

OURS="$SCRIPT_DIR/payload/UnityPlayer.dylib"
TSV="$SCRIPT_DIR/payload/BermudaVietnamese/strings_vi.tsv"
if [ ! -f "$OURS" ] || [ ! -f "$TSV" ]; then
    echo "ERROR: payload files missing - unzip the whole pack first." >&2
    exit 1
fi

OURS_HASH="$(sha256_upper "$OURS")"
TSV_HASH="$(sha256_upper "$TSV")"
SUMS="$SCRIPT_DIR/SHA256SUMS.txt"
if [ -f "$SUMS" ]; then
    EXP_UP="$(grep -E 'payload/UnityPlayer\.dylib$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    EXP_TSV="$(grep -E 'payload/BermudaVietnamese/strings_vi\.tsv$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    if [ -n "$EXP_UP" ] && [ "$EXP_UP" != "$OURS_HASH" ]; then
        echo "ERROR: payload/UnityPlayer.dylib does not match SHA256SUMS.txt - the download is damaged." >&2
        exit 1
    fi
    if [ -n "$EXP_TSV" ] && [ "$EXP_TSV" != "$TSV_HASH" ]; then
        echo "ERROR: payload/BermudaVietnamese/strings_vi.tsv does not match SHA256SUMS.txt - the download is damaged." >&2
        exit 1
    fi
fi

# Check GameAssembly.dylib.orig (if Trainer is installed) or GameAssembly.dylib against tested build
GA_CHECK="$GAME_DIR/Contents/Frameworks/GameAssembly.dylib.orig"
[ -f "$GA_CHECK" ] || GA_CHECK="$GAME_DIR/Contents/Frameworks/GameAssembly.dylib"
if [ -f "$GA_CHECK" ]; then
    GA_HASH="$(sha256_upper "$GA_CHECK")"
    if [ "$GA_HASH" != "$REF_GA_HASH" ]; then
        echo "WARNING: GameAssembly differs from the tested build ($GA_HASH)." >&2
        echo "         The pack resolves methods by name and skips missing ones, so Vietnamese may be incomplete." >&2
    fi
fi

DST_UP="$GAME_DIR/Contents/Frameworks/UnityPlayer.dylib"
ORIG_UP="$GAME_DIR/Contents/Frameworks/UnityPlayer.dylib.orig"

if ! is_our_dylib "$DST_UP"; then
    cp -pf "$DST_UP" "$ORIG_UP"
    echo "Backed up original UnityPlayer.dylib -> UnityPlayer.dylib.orig"
elif [ ! -f "$ORIG_UP" ]; then
    echo "ERROR: $DST_UP already looks like the Vietnamese proxy, but UnityPlayer.dylib.orig is missing." >&2
    exit 1
fi

cp -f "$OURS" "$DST_UP"
chmod 755 "$DST_UP"
xattr -d com.apple.quarantine "$DST_UP" 2>/dev/null || true

mkdir -p "$GAME_DIR/BermudaVietnamese"
DST_TSV="$GAME_DIR/BermudaVietnamese/strings_vi.tsv"
cp -f "$TSV" "$DST_TSV"
chmod 644 "$DST_TSV"

if [ "$(sha256_upper "$DST_UP")" != "$OURS_HASH" ] || [ "$(sha256_upper "$DST_TSV")" != "$TSV_HASH" ]; then
    echo "ERROR: Install verification failed (SHA-256 mismatch after copy)." >&2
    exit 1
fi

printf 'Contents/Frameworks/UnityPlayer.dylib\nBermudaVietnamese/strings_vi.tsv\n' > "$GAME_DIR/$MANIFEST_NAME"

echo ""
echo "Installed the Down in Bermuda macOS Vietnamese Language Pack into:"
echo "  $GAME_DIR"
echo "Start the game, open Options -> Language and select 'Tieng Viet' (replaces Francais (Canada))."

#!/usr/bin/env bash
# Turmoil - macOS Vietnamese Language Pack v1.0.0 installer (UnityPlayer.dylib proxy).
# Never touches libmonobdwgc-2.0.dylib / Trainer files, so Trainer and Vietnamese pack coexist in any order.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NAME="Turmoil"
MANIFEST_NAME="Turmoil_Vietnamese_macOS_install_manifest.txt"
MARKER="TVI-MAC-DYLIB-MARKER"
REF_UP_HASH="D2C797BBE958FA9AD56161A6BED729C3965603343719051B1D63A22A02992194"
REF_MONO_HASH="54DE88C4D0CA8BA53D851E367BC07F202DBED6AC4D7F855A4483FBB043681990"

resolve_app_dir() {
    local p="$1"
    [ -n "$p" ] || return 1
    if [ -f "$p/Contents/MacOS/$BIN_NAME" ] && [ -f "$p/Contents/Frameworks/UnityPlayer.dylib" ]; then
        printf '%s\n' "$p"
        return 0
    fi
    if [ -f "$p/Turmoil.app/Contents/MacOS/$BIN_NAME" ] && [ -f "$p/Turmoil.app/Contents/Frameworks/UnityPlayer.dylib" ]; then
        printf '%s\n' "$p/Turmoil.app"
        return 0
    fi
    return 1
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
    resolve_app_dir "$root" && return 0
    local sub
    for sub in "$root"/*; do
        [ -d "$sub" ] || continue
        resolve_app_dir "$sub" && return 0
    done
    return 1
}

find_game() {
    local jl="$HOME/Library/Application Support/com.epicgames.eglv2/installations.jsonl"
    if [ -f "$jl" ]; then
        local loc
        while IFS= read -r loc; do
            resolve_app_dir "$loc" && return 0
        done < <(grep -oE '"(dir|install_?[Ll]ocation|path)"[[:space:]]*:[[:space:]]*"[^"]+"' "$jl" 2>/dev/null | sed -E 's/^"[^"]+"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' || true)
    fi

    local man_dir
    for man_dir in "$HOME/Library/Application Support/Epic/EpicGamesLauncher/Data/Manifests" "/Users/Shared/Epic/EpicGamesLauncher/Data/Manifests"; do
        if [ -d "$man_dir" ]; then
            local item loc
            for item in "$man_dir"/*.item; do
                [ -f "$item" ] || continue
                loc="$(grep -oE '"InstallLocation"[[:space:]]*:[[:space:]]*"[^"]+"' "$item" 2>/dev/null | sed -E 's/^"InstallLocation"[[:space:]]*:[[:space:]]*"([^"]+)"$/\1/' | head -n 1 || true)"
                resolve_app_dir "$loc" && return 0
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
        find_in_folder "$dir" && return 0
    done
    return 1
}

RAW_ARG="${1:-}"
if [ -z "$RAW_ARG" ]; then
    APP_DIR="$(find_game || true)"
else
    RAW_ARG="${RAW_ARG%\"}"
    RAW_ARG="${RAW_ARG#\"}"
    RAW_ARG="${RAW_ARG%\'}"
    RAW_ARG="${RAW_ARG#\'}"
    RAW_ARG="${RAW_ARG%/}"
    APP_DIR="$(resolve_app_dir "$RAW_ARG" || true)"
fi
if [ -z "${APP_DIR:-}" ]; then
    read -r -p "Game folder not found automatically. Paste the Turmoil folder or Turmoil.app path: " RAW_ARG
    RAW_ARG="${RAW_ARG%\"}"
    RAW_ARG="${RAW_ARG#\"}"
    RAW_ARG="${RAW_ARG%\'}"
    RAW_ARG="${RAW_ARG#\'}"
    RAW_ARG="${RAW_ARG%/}"
    APP_DIR="$(resolve_app_dir "$RAW_ARG" || true)"
fi

if [ -z "${APP_DIR:-}" ]; then
    echo "ERROR: 'Turmoil.app' / 'UnityPlayer.dylib' not found." >&2
    exit 1
fi

if pgrep -x "$BIN_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Turmoil first, then run the installer again." >&2
    exit 1
fi

OURS="$SCRIPT_DIR/payload/UnityPlayer.dylib"
TSV="$SCRIPT_DIR/payload/TurmoilVietnamese/strings_vi.tsv"
F_REG="$SCRIPT_DIR/payload/TurmoilVietnamese/fonts/Spectral-Regular.ttf"
F_BOLD="$SCRIPT_DIR/payload/TurmoilVietnamese/fonts/Spectral-Bold.ttf"
F_LIC="$SCRIPT_DIR/payload/TurmoilVietnamese/fonts/OFL-Spectral.txt"
if [ ! -f "$OURS" ] || [ ! -f "$TSV" ] || [ ! -f "$F_REG" ] || [ ! -f "$F_BOLD" ]; then
    echo "ERROR: payload files missing - unzip the whole pack first." >&2
    exit 1
fi

OURS_HASH="$(sha256_upper "$OURS")"
TSV_HASH="$(sha256_upper "$TSV")"
SUMS="$SCRIPT_DIR/SHA256SUMS.txt"
if [ -f "$SUMS" ]; then
    EXP_UP="$(grep -E 'payload/UnityPlayer\.dylib$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    EXP_TSV="$(grep -E 'payload/TurmoilVietnamese/strings_vi\.tsv$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    if [ -n "$EXP_UP" ] && [ "$EXP_UP" != "$OURS_HASH" ]; then
        echo "ERROR: payload/UnityPlayer.dylib does not match SHA256SUMS.txt - download is damaged." >&2
        exit 1
    fi
    if [ -n "$EXP_TSV" ] && [ "$EXP_TSV" != "$TSV_HASH" ]; then
        echo "ERROR: payload/TurmoilVietnamese/strings_vi.tsv does not match SHA256SUMS.txt - download is damaged." >&2
        exit 1
    fi
fi

MONO_CHECK="$APP_DIR/Contents/Frameworks/libmonobdwgc-2.0.dylib.orig"
[ -f "$MONO_CHECK" ] || MONO_CHECK="$APP_DIR/Contents/Frameworks/libmonobdwgc-2.0.dylib"
if [ -f "$MONO_CHECK" ]; then
    MONO_HASH="$(sha256_upper "$MONO_CHECK")"
    if [ "$MONO_HASH" != "$REF_MONO_HASH" ]; then
        echo "WARNING: libmonobdwgc-2.0.dylib differs from the tested build ($MONO_HASH)." >&2
    fi
fi

DST_UP="$APP_DIR/Contents/Frameworks/UnityPlayer.dylib"
ORIG_UP="$APP_DIR/Contents/Frameworks/UnityPlayer.dylib.orig"

if ! is_our_dylib "$DST_UP"; then
    UP_HASH="$(sha256_upper "$DST_UP")"
    if [ "$UP_HASH" != "$REF_UP_HASH" ]; then
        echo "WARNING: Original UnityPlayer.dylib hash differs from tested build ($UP_HASH)." >&2
    fi
    cp -pf "$DST_UP" "$ORIG_UP"
    echo "Backed up original UnityPlayer.dylib -> UnityPlayer.dylib.orig"
elif [ ! -f "$ORIG_UP" ]; then
    echo "ERROR: $DST_UP already looks like the Vietnamese proxy, but UnityPlayer.dylib.orig is missing." >&2
    exit 1
fi

cp -f "$OURS" "$DST_UP"
chmod 755 "$DST_UP"
xattr -dr com.apple.quarantine "$DST_UP" 2>/dev/null || true

DST_DIR="$APP_DIR/Contents/Frameworks/TurmoilVietnamese"
mkdir -p "$DST_DIR/fonts"
cp -f "$TSV" "$DST_DIR/strings_vi.tsv"
cp -f "$F_REG" "$DST_DIR/fonts/Spectral-Regular.ttf"
cp -f "$F_BOLD" "$DST_DIR/fonts/Spectral-Bold.ttf"
[ -f "$F_LIC" ] && cp -f "$F_LIC" "$DST_DIR/fonts/OFL-Spectral.txt"
chmod 644 "$DST_DIR/strings_vi.tsv" "$DST_DIR/fonts/"*

if [ "$(sha256_upper "$DST_UP")" != "$OURS_HASH" ] || [ "$(sha256_upper "$DST_DIR/strings_vi.tsv")" != "$TSV_HASH" ]; then
    echo "ERROR: Install verification failed (SHA-256 mismatch after copy)." >&2
    exit 1
fi

printf 'Contents/Frameworks/UnityPlayer.dylib\nContents/Frameworks/TurmoilVietnamese\n' > "$APP_DIR/$MANIFEST_NAME"
echo ""
echo "Installed the Turmoil macOS Vietnamese Language Pack v1.0.0 into:"
echo "  $APP_DIR"
echo "Launch Turmoil — 'Tiếng Việt' is active by default (also selectable as the 16th button in Language Settings, or toggle live with F10 / Cmd+Shift+V)."

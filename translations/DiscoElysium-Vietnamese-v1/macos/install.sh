#!/usr/bin/env bash
# Disco Elysium - macOS Vietnamese Language Pack v1.3.0 installer (UnityPlayer.dylib proxy).
# Never touches GameAssembly.dylib / Trainer files, so Trainer and Vietnamese pack coexist cleanly.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROC_NAME="Disco Elysium"
MANIFEST_REL="Contents/Frameworks/.disco_vi_macos_manifest.txt"
MARKER="DVI-MAC-DYLIB-MARKER"
REF_GA_HASH="EE082078D378859548ABA607B00788E7ADAA1467362478DA45D6E6384C71A2C2"
REF_UP_HASH="B63D4848AD4887D6B387DDD6893545B1842952E34C0AC91702F1ACAB7441E290"

resolve_app_dir() {
    local p="$1"
    [ -n "$p" ] || return 1
    p="${p%\"}" ; p="${p#\"}" ; p="${p%\'}" ; p="${p#\'}" ; p="${p%/}"
    local cand
    for cand in "$p" "$p/disco.app" "$p/Disco Elysium.app"; do
        if [ -f "$cand/Contents/MacOS/$PROC_NAME" ] && \
           [ -f "$cand/Contents/Frameworks/UnityPlayer.dylib" ] && \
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
            if res="$(resolve_app_dir "$loc")"; then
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
                if res="$(resolve_app_dir "$loc")"; then
                    printf '%s\n' "$res"
                    return 0
                fi
            done
        fi
    done

    local dir sub res
    for dir in \
        "$HOME/Games/DiscoElysium" \
        "$HOME/Games" \
        "/Applications" \
        "$HOME/Applications" \
        "$HOME/Library/Application Support/Steam/steamapps/common"
    do
        [ -d "$dir" ] || continue
        if res="$(resolve_app_dir "$dir")"; then
            printf '%s\n' "$res"
            return 0
        fi
        for sub in "$dir"/*; do
            [ -d "$sub" ] || continue
            if res="$(resolve_app_dir "$sub")"; then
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
    APP_DIR="$(resolve_app_dir "$RAW_INPUT" || true)"
else
    APP_DIR="$(find_game || true)"
fi

if [ -z "$APP_DIR" ]; then
    read -r -p "Disco Elysium (disco.app) not found automatically. Drag or paste the game folder path: " RAW_INPUT
    APP_DIR="$(resolve_app_dir "$RAW_INPUT" || true)"
fi

if [ -z "$APP_DIR" ]; then
    echo "ERROR: Could not locate disco.app / UnityPlayer.dylib in '$RAW_INPUT'." >&2
    exit 1
fi

if pgrep -x "$PROC_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Disco Elysium first, then run the installer again." >&2
    exit 1
fi

OURS="$SCRIPT_DIR/payload/UnityPlayer.dylib"
TSV="$SCRIPT_DIR/payload/DiscoElysiumVI/ui_vi.tsv"
DLG_TSV="$SCRIPT_DIR/payload/DiscoElysiumVI/dialogue_vi.tsv"
CREAM="$SCRIPT_DIR/payload/DiscoElysiumVI/custom/README.txt"
FONTS_SRC="$SCRIPT_DIR/payload/DiscoElysiumVI/fonts"
if [ ! -f "$OURS" ] || [ ! -f "$TSV" ] || [ ! -f "$DLG_TSV" ] || [ ! -d "$FONTS_SRC" ]; then
    echo "ERROR: payload files missing - unzip the whole pack first." >&2
    exit 1
fi

OURS_HASH="$(sha256_upper "$OURS")"
TSV_HASH="$(sha256_upper "$TSV")"
DLG_HASH="$(sha256_upper "$DLG_TSV")"
SUMS="$SCRIPT_DIR/SHA256SUMS.txt"
if [ -f "$SUMS" ]; then
    EXP_UP="$(grep -E 'payload/UnityPlayer\.dylib$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    EXP_TSV="$(grep -E 'payload/DiscoElysiumVI/ui_vi\.tsv$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    EXP_DLG="$(grep -E 'payload/DiscoElysiumVI/dialogue_vi\.tsv$' "$SUMS" | awk '{print toupper($1)}' | head -n 1 || true)"
    if [ -n "$EXP_UP" ] && [ "$EXP_UP" != "$OURS_HASH" ]; then
        echo "ERROR: payload/UnityPlayer.dylib does not match SHA256SUMS.txt." >&2
        exit 1
    fi
    if [ -n "$EXP_TSV" ] && [ "$EXP_TSV" != "$TSV_HASH" ]; then
        echo "ERROR: payload/DiscoElysiumVI/ui_vi.tsv does not match SHA256SUMS.txt." >&2
        exit 1
    fi
    if [ -n "$EXP_DLG" ] && [ "$EXP_DLG" != "$DLG_HASH" ]; then
        echo "ERROR: payload/DiscoElysiumVI/dialogue_vi.tsv does not match SHA256SUMS.txt." >&2
        exit 1
    fi
    for fp in "$FONTS_SRC"/*; do
        [ -f "$fp" ] || continue
        fn="$(basename "$fp")"
        exp_f="$(awk -v tgt="payload/DiscoElysiumVI/fonts/$fn" '$2 == tgt {print toupper($1); exit}' "$SUMS" || true)"
        if [ -n "$exp_f" ] && [ "$exp_f" != "$(sha256_upper "$fp")" ]; then
            echo "ERROR: payload/DiscoElysiumVI/fonts/$fn does not match SHA256SUMS.txt." >&2
            exit 1
        fi
    done
fi

GA_CHECK="$APP_DIR/Contents/Frameworks/GameAssembly.dylib.orig"
[ -f "$GA_CHECK" ] || GA_CHECK="$APP_DIR/Contents/Frameworks/GameAssembly.dylib"
if [ -f "$GA_CHECK" ]; then
    GA_HASH="$(sha256_upper "$GA_CHECK")"
    if [ "$GA_HASH" != "$REF_GA_HASH" ]; then
        echo "WARNING: GameAssembly differs from tested build ($GA_HASH); resolving methods by name." >&2
    fi
fi

DST_UP="$APP_DIR/Contents/Frameworks/UnityPlayer.dylib"
ORIG_UP="$APP_DIR/Contents/Frameworks/UnityPlayer.dylib.orig"

if ! is_our_dylib "$DST_UP"; then
    cp -pf "$DST_UP" "$ORIG_UP"
    echo "Backed up original UnityPlayer.dylib -> UnityPlayer.dylib.orig"
elif [ ! -f "$ORIG_UP" ]; then
    echo "ERROR: $DST_UP already looks like the Vietnamese proxy, but UnityPlayer.dylib.orig is missing." >&2
    exit 1
fi

ORIG_UP_HASH="$(sha256_upper "$ORIG_UP")"
if [ "$ORIG_UP_HASH" != "$REF_UP_HASH" ]; then
    echo "WARNING: UnityPlayer.dylib.orig differs from tested build ($ORIG_UP_HASH)." >&2
fi

cp -f "$OURS" "$DST_UP"
chmod 755 "$DST_UP"
xattr -dr com.apple.quarantine "$DST_UP" 2>/dev/null || true
codesign --force --sign - "$DST_UP" 2>/dev/null || true

DST_VI_DIR="$APP_DIR/Contents/Resources/Data/DiscoElysiumVI"
mkdir -p "$DST_VI_DIR/custom" "$DST_VI_DIR/fonts"
cp -f "$TSV" "$DST_VI_DIR/ui_vi.tsv"
chmod 644 "$DST_VI_DIR/ui_vi.tsv"
cp -f "$DLG_TSV" "$DST_VI_DIR/dialogue_vi.tsv"
chmod 644 "$DST_VI_DIR/dialogue_vi.tsv"
if [ -f "$CREAM" ]; then
    cp -f "$CREAM" "$DST_VI_DIR/custom/README.txt"
    chmod 644 "$DST_VI_DIR/custom/README.txt"
fi
for fp in "$FONTS_SRC"/*; do
    [ -f "$fp" ] || continue
    fn="$(basename "$fp")"
    cp -f "$fp" "$DST_VI_DIR/fonts/$fn"
    chmod 644 "$DST_VI_DIR/fonts/$fn"
    if [ "$(sha256_upper "$DST_VI_DIR/fonts/$fn")" != "$(sha256_upper "$fp")" ]; then
        echo "ERROR: Install verification failed for fonts/$fn (SHA-256 mismatch after copy)." >&2
        exit 1
    fi
done

USER_CUSTOM="$HOME/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI/custom"
mkdir -p "$USER_CUSTOM"
if [ -f "$CREAM" ] && [ ! -f "$USER_CUSTOM/README.txt" ]; then
    cp -f "$CREAM" "$USER_CUSTOM/README.txt"
fi

if [ "$(sha256_upper "$DST_UP")" != "$OURS_HASH" ] || \
   [ "$(sha256_upper "$DST_VI_DIR/ui_vi.tsv")" != "$TSV_HASH" ] || \
   [ "$(sha256_upper "$DST_VI_DIR/dialogue_vi.tsv")" != "$DLG_HASH" ]; then
    echo "ERROR: Install verification failed (SHA-256 mismatch after copy)." >&2
    exit 1
fi

{
    printf 'Contents/Frameworks/UnityPlayer.dylib\n'
    printf 'Contents/Resources/Data/DiscoElysiumVI/ui_vi.tsv\n'
    printf 'Contents/Resources/Data/DiscoElysiumVI/dialogue_vi.tsv\n'
    for fp in "$DST_VI_DIR/fonts"/*; do
        [ -f "$fp" ] || continue
        printf 'Contents/Resources/Data/DiscoElysiumVI/fonts/%s\n' "$(basename "$fp")"
    done
} > "$APP_DIR/$MANIFEST_REL"

echo ""
echo "Installed Disco Elysium macOS Vietnamese Pack v1.3.0 into:"
echo "  $APP_DIR"
echo ""
echo "Full 100% Vietnamese translation (79,558 UI, items, thoughts, tasks & story dialogues) is active!"
echo "  - Native 'TIẾNG VIỆT' option added inside Options -> Settings -> Language."
echo "  - Press F10 or Cmd+Shift+V anytime in-game to toggle Tiếng Việt <-> English."
echo "  - Optional user overrides: drop any custom .po/.tsv file into:"
echo "      $USER_CUSTOM"

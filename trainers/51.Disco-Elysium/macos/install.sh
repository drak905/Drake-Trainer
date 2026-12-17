#!/usr/bin/env bash
# Disco Elysium - macOS Trainer v1.0.0 installer (GameAssembly.dylib Universal proxy).
# Safe to re-run and coexists with the Vietnamese pack (UnityPlayer.dylib proxy) in any order.
# Usage: ./install.sh ["/Users/you/Games/DiscoElysium"]  (or path to disco.app)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROC_NAME="Disco Elysium"
MANIFEST_REL="Contents/Frameworks/.disco_trainer_macos_manifest.txt"
MARKER="DE-TRAINER-DYLIB-MARKER"
REF_GA_HASH="EE082078D378859548ABA607B00788E7ADAA1467362478DA45D6E6384C71A2C2"

resolve_app_dir() {
    local p="$1"
    [ -n "$p" ] || return 1
    p="${p%\"}" ; p="${p#\"}" ; p="${p%\'}" ; p="${p#\'}" ; p="${p%/}"
    local cand
    for cand in "$p" "$p/disco.app" "$p/Disco Elysium.app"; do
        if [ -f "$cand/Contents/MacOS/$PROC_NAME" ] && \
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

    local dir sub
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
    echo "ERROR: Could not locate disco.app / GameAssembly.dylib in '$RAW_INPUT'." >&2
    exit 1
fi

if pgrep -x "$PROC_NAME" >/dev/null 2>&1; then
    echo "ERROR: Close Disco Elysium first, then run the installer again." >&2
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
        echo "ERROR: payload/GameAssembly.dylib does not match SHA256SUMS.txt - download may be corrupted." >&2
        exit 1
    fi
fi

DST="$APP_DIR/Contents/Frameworks/GameAssembly.dylib"
ORIG="$APP_DIR/Contents/Frameworks/GameAssembly.dylib.orig"

if ! is_our_dylib "$DST"; then
    cp -pf "$DST" "$ORIG"
    echo "Backed up original GameAssembly.dylib -> GameAssembly.dylib.orig"
elif [ ! -f "$ORIG" ]; then
    echo "ERROR: $DST already looks like the trainer, but GameAssembly.dylib.orig is missing." >&2
    exit 1
fi

ORIG_HASH="$(sha256_upper "$ORIG")"
if [ "$ORIG_HASH" != "$REF_GA_HASH" ]; then
    echo "WARNING: GameAssembly.dylib.orig differs from the tested build ($ORIG_HASH)." >&2
    echo "         The trainer looks up all IL2CPP methods by name and skips any missing targets." >&2
fi

cp -f "$OURS" "$DST"
chmod 755 "$DST"
xattr -dr com.apple.quarantine "$DST" 2>/dev/null || true
codesign --force --sign - "$DST" 2>/dev/null || true

DST_HASH="$(sha256_upper "$DST")"
if [ "$DST_HASH" != "$OURS_HASH" ]; then
    echo "ERROR: Install verification failed (SHA-256 mismatch on GameAssembly.dylib)." >&2
    exit 1
fi

printf 'Contents/Frameworks/GameAssembly.dylib\n' > "$APP_DIR/$MANIFEST_REL"

echo ""
echo "Installed Disco Elysium macOS Trainer v1.0.0 into:"
echo "  $APP_DIR"
echo ""
echo "Controls:"
echo "  F9 / Insert / Cmd+Shift+M : Open / close in-game Trainer menu"
echo "  F11                       : Toggle menu Tiếng Việt / English"
echo "  F1..F8                    : Cheats (God Mode, +100 Réal, Unlim Money/Heal, +5 SP/+500 XP, Speed x2, Pass Checks, Show Items, Full Heal & Finish Thoughts)"
echo ""
echo "Tip: Back up your saves before testing:"
echo "  ~/Library/Application Support/com.zaumstudio.discoelysium/SaveGames/"

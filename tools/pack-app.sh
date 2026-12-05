#!/usr/bin/env bash
# Builds an app and packs it as <id>-<version>.spore.
#   tools/pack-app.sh APPDIR [OUTDIR]
# APPDIR holds app.json and the C sources (*.c) or a Rust crate (Cargo.toml); files in APPDIR/assets go
# into the package too. A language or keyboard pack ("type": "lang" or
# "keyboard") has no sources: only app.json and assets/ are packed. Needs the spore tool of the OS (built with the host
# build of mosscode): set SPORE=/path/to/spore or put it on the PATH.
set -euo pipefail

SDK=$(cd "$(dirname "$0")/.." && pwd)
app=$(cd "$1" && pwd)
out=${2:-.}
SPORE=${SPORE:-$(command -v spore || echo "$SDK/../mosscode/build-host/spore")}
if [ ! -x "$SPORE" ]; then
    echo "spore tool not found; build mosscode (cmake -S host -B build-host) or set SPORE" >&2
    exit 1
fi

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
cp "$app/app.json" "$stage/"
if [ -d "$app/assets" ]; then
    cp -r "$app/assets" "$stage/"
fi
if ! grep -Eq '"type"[[:space:]]*:[[:space:]]*"(lang|keyboard)"' "$app/app.json"; then
    if [ -f "$app/Cargo.toml" ]; then
        "$SDK/tools/build-rust-app.sh" "$app" "$stage/app.wasm"
    else
        "$SDK/tools/build-app.sh" "$stage/app.wasm" "$app"/*.c
    fi
fi
mkdir -p "$out"
cd "$out"
"$SPORE" pack "$stage"

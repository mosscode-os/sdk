#!/usr/bin/env bash
# Builds an app (C sources, or a Rust crate with Cargo.toml) and puts it unpacked on a microSD card for the developer
# mode (Settings → Apps → developer mode on the device; no signature needed).
#   tools/push-app.sh APPDIR CARD
# CARD is the card's mount point on this computer (e.g. /media/$USER/SD).
# The app goes to CARD/apps/<id>/ (app.json, app.wasm, assets/); an app
# installed from the store with the same id is replaced.
set -euo pipefail

SDK=$(cd "$(dirname "$0")/.." && pwd)
app=$(cd "${1:?usage: push-app.sh APPDIR CARD}" && pwd)
card=${2:?usage: push-app.sh APPDIR CARD}
if [ ! -d "$card" ]; then
    echo "push-app.sh: $card is no directory (is the card mounted?)" >&2
    exit 1
fi
id=$(grep -o '"id"[[:space:]]*:[[:space:]]*"[^"]*"' "$app/app.json" | head -n1 | sed 's/.*"\([^"]*\)"$/\1/')
if [ -z "$id" ]; then
    echo "push-app.sh: no id in $app/app.json" >&2
    exit 1
fi
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
if [ -f "$app/Cargo.toml" ]; then
    "$SDK/tools/build-rust-app.sh" "$app" "$stage/app.wasm"
else
    "$SDK/tools/build-app.sh" "$stage/app.wasm" "$app"/*.c
fi
dest=$card/apps/$id
rm -rf "$dest"
mkdir -p "$dest"
cp "$app/app.json" "$stage/app.wasm" "$dest/"
if [ -d "$app/assets" ]; then
    cp -r "$app/assets" "$dest/"
fi
sync
echo "$id -> $dest (switch on the developer mode on the device to load it)"

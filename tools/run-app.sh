#!/usr/bin/env bash
# Builds an app (C sources, or a Rust crate with Cargo.toml) and starts it in the Mosscode simulator, unpacked on a
# simulated microSD card in developer mode (no signature needed).
#   tools/run-app.sh APPDIR [SIMULATOR OPTIONS...]
# e.g. tools/run-app.sh hello --lang en, or --headless --screenshot out.bmp.
# The card (with the app's data folder) stays in APPDIR/build/sd between runs.
# Needs the simulator of the OS host build: set MC_SIM=/path/to/mc_sim, else
# ../mosscode/build-host/mc_sim next to the SDK.
set -euo pipefail

SDK=$(cd "$(dirname "$0")/.." && pwd)
app=$(cd "${1:?usage: run-app.sh APPDIR [SIMULATOR OPTIONS...]}" && pwd)
shift
SIM=${MC_SIM:-$SDK/../mosscode/build-host/mc_sim}
if [ ! -x "$SIM" ]; then
    echo "simulator not found; build mosscode (cmake -S host -B build-host && cmake --build build-host) or set MC_SIM" >&2
    exit 1
fi
id=$(grep -o '"id"[[:space:]]*:[[:space:]]*"[^"]*"' "$app/app.json" | head -n1 | sed 's/.*"\([^"]*\)"$/\1/')
if [ -z "$id" ]; then
    echo "run-app.sh: no id in $app/app.json" >&2
    exit 1
fi
sd=$app/build/sd
dest=$sd/apps/$id
rm -rf "$dest"
mkdir -p "$dest"
cp "$app/app.json" "$dest/"
if [ -d "$app/assets" ]; then
    cp -r "$app/assets" "$dest/"
fi
if [ -f "$app/Cargo.toml" ]; then
    "$SDK/tools/build-rust-app.sh" "$app" "$dest/app.wasm"
else
    "$SDK/tools/build-app.sh" "$dest/app.wasm" "$app"/*.c
fi
exec "$SIM" --sd "$sd" --devmode --open "$id" "$@"

#!/usr/bin/env bash
# Builds a Mosscode WebAssembly app written in Rust (a cdylib crate that
# uses the crate rust/mosscode of the SDK).
#   tools/build-rust-app.sh CRATEDIR OUT.wasm
# Needs cargo and the Rust target wasm32v1-none (WebAssembly 1.0 without the
# newer features the OS's interpreter leaves out; Arch: package rust-wasm,
# rustup: rustup target add wasm32v1-none). One 64 KiB memory, 8 KiB stack.
set -euo pipefail

crate=$(cd "${1:?usage: build-rust-app.sh CRATEDIR OUT.wasm}" && pwd)
out=${2:?usage: build-rust-app.sh CRATEDIR OUT.wasm}
target=wasm32v1-none
RUSTFLAGS="-C link-arg=--initial-memory=65536 -C link-arg=--max-memory=65536 -C link-arg=-zstack-size=8192 \
-C link-arg=--no-entry -C link-arg=--export=app_main -C link-arg=--strip-all" \
    cargo build --quiet --release --offline --target "$target" --manifest-path "$crate/Cargo.toml" \
    --target-dir "$crate/target"
name=$(grep -m1 '^name' "$crate/Cargo.toml" | sed 's/.*"\(.*\)".*/\1/' | tr '-' '_')
cp "$crate/target/$target/release/$name.wasm" "$out"
echo "$out: $(wc -c < "$out") bytes"

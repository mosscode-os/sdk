#!/usr/bin/env bash
# Builds a Mosscode WebAssembly app from C sources.
#   tools/build-app.sh OUT.wasm SOURCE.c [SOURCE.c ...]
# Needs clang with the wasm32 target and wasm-ld (LLVM lld). No WASI SDK.
set -euo pipefail

SDK=$(cd "$(dirname "$0")/.." && pwd)
CC=${CC:-clang}
out=$1
shift

# One 64 KiB page of linear memory, 8 KiB of it stack. Apps have no heap.
"$CC" --target=wasm32 -O2 -std=c11 -ffreestanding -nostdlib \
    -Wall -Wextra -Werror \
    -I "$SDK/include" \
    -Wl,--no-entry -Wl,--export=app_main \
    -Wl,--initial-memory=65536 -Wl,--max-memory=65536 -Wl,-z,stack-size=8192 \
    -Wl,--strip-all \
    -o "$out" "$@" "$SDK/lib/mosscode_rt.c" "$SDK/lib/mosscode_ndef.c"
echo "$out: $(wc -c < "$out") bytes"

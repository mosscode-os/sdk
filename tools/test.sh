#!/usr/bin/env bash
# Tests of the SDK: the NDEF helpers on the host (with ASan/UBSan) and a
# WebAssembly build of the runtime and helpers with the app flags.
#   tools/test.sh
set -euo pipefail

SDK=$(cd "$(dirname "$0")/.." && pwd)
CC=${CC:-clang}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

"$CC" -std=c11 -O1 -g -Wall -Wextra -Werror -Wno-unknown-attributes -fsanitize=address,undefined \
    -fno-sanitize-recover=all -I "$SDK/include" -o "$OUT/test_ndef" "$SDK/test/test_ndef.c" "$SDK/lib/mosscode_ndef.c"
"$OUT/test_ndef"

# Every exported helper must build for wasm32 without libc.
cat > "$OUT/use.c" <<'C'
#include "mosscode_ndef.h"
MC_APP_MAIN
{
    static uint8_t msg[256];
    mc_ndef_writer_t w;
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    mc_ndef_add_text(&w, "de", "Moos");
    mc_ndef_add_vcard(&w, "Moos", "1", "m@example.org");
    size_t pos = 0;
    mc_ndef_record_t r;
    char out[64];
    while (mc_ndef_next(msg, w.len, &pos, &r) == MC_OK) {
        mc_ndef_text(&r, 0, 0, out, sizeof(out));
        mc_ndef_uri(&r, out, sizeof(out));
        mc_ndef_vcard_get(&r, "FN", out, sizeof(out));
    }
    return (int32_t)w.len;
}
C
"$SDK/tools/build-app.sh" "$OUT/use.wasm" "$OUT/use.c" >/dev/null
echo "wasm build: ok"

# A new app from the template builds as it is.
( cd "$OUT" && "$SDK/tools/new-app.sh" org.example.fresh fresh >/dev/null )
"$SDK/tools/build-app.sh" "$OUT/fresh.wasm" "$OUT/fresh/app.c" >/dev/null
grep -q '"id": "org.example.fresh"' "$OUT/fresh/app.json"
if "$SDK/tools/new-app.sh" os.bad "$OUT/bad" >/dev/null 2>&1; then
    echo "new-app.sh took an os.* id" >&2
    exit 1
fi
echo "template: ok"

# Rust: the raw imports match the header, and the example builds without
# a start function, exporting only app_main and the memory.
python3 "$SDK/rust/gen_sys.py" --check
if rustc --print target-list 2>/dev/null | grep -qx wasm32v1-none && [ -d "$(rustc --print sysroot)/lib/rustlib/wasm32v1-none" ]; then
    cp -r "$SDK/rust/examples/zaehler" "$OUT/zaehler"
    sed -i "s|path = \"../../mosscode\"|path = \"$SDK/rust/mosscode\"|" "$OUT/zaehler/Cargo.toml"
    "$SDK/tools/build-rust-app.sh" "$OUT/zaehler" "$OUT/zaehler.wasm" >/dev/null
    python3 - "$OUT/zaehler.wasm" <<'PY'
import sys
d = open(sys.argv[1], "rb").read()
def leb(b, i):
    r = s = 0
    while True:
        x = b[i]; i += 1; r |= (x & 0x7F) << s; s += 7
        if x < 0x80:
            return r, i
i, exports, start = 8, [], False
while i < len(d):
    sid = d[i]; i += 1
    size, i = leb(d, i)
    body = d[i:i + size]
    if sid == 8:
        start = True
    if sid == 7:
        n, j = leb(body, 0)
        for _ in range(n):
            l, j = leb(body, j); exports.append(body[j:j + l].decode()); j += l + 1; _, j = leb(body, j)
    i += size
assert not start, "start function"
assert sorted(exports) == ["app_main", "memory"], exports
assert len(d) < 65536, len(d)
PY
    echo "rust: ok"
else
    echo "rust: skipped (no wasm32v1-none target)"
fi

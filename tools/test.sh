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

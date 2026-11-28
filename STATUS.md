# STATUS – Mosscode SDK

## Aktueller Stand
- Version 0.1.0, passt zu Gate-ABI 0.1 (mosscode v0.9.0).
- `include/mosscode.h`: UI, Ereignisse, Mitteilungen, Key/Value-Speicher, Zeit, Log.
- `lib/mosscode_rt.c`: Mini-Laufzeit ohne libc (memcpy, memset, strlen, mc_itoa, mc_strlcat).
- `tools/build-app.sh`: baut mit clang + wasm-ld, 64 KiB Speicher, 8 KiB Stack.
- Beispiel `examples/counter`, im OS als eingebettete App enthalten.

## Offene Aufgaben
- Paket-Werkzeug (`spore new/build/pack/run/push`) und Manifest `app.json`.
- Simulator für App-Entwickler (OS-Simulator mit geladener .wasm-Datei).
- Weitere Importe: Frontlicht, Systeminfo, Voll-Refresh, Netz, Mesh.
- Rust-Bindings.

## Entscheidungen
- Kein WASI und keine libc: kleinere Module, keine Abhängigkeit vom WASI-SDK; was Apps brauchen, liefert die Mini-Laufzeit.
- ABI-Werte (Fehlercodes, Widget- und Ereignisarten) sind fest und gleich zu den Werten im OS.

## Bekannte Probleme
- Kein Test im SDK selbst; geprüft wird das Beispiel im OS (Simulator-Demo, Sandbox-Tests).

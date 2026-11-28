# STATUS – Mosscode SDK

## Aktueller Stand
- Version 0.3.0, Header für Gate-ABI 0.4 (mosscode v0.15.0): Dateien (`mc_fs_*`, Recht `SD`) und Seiten-Widget `MC_UI_PAGE`. Apps mit `os_min` 0.1 laufen weiter ab mosscode v0.9.0.
- Beispiel `examples/reader` (`org.mosscode.reader`, 1.1.0): Leser für `.txt` aus `/books`, große Schrift (Standard) umschaltbar.
- Manifest `app.json` (Beispiel `examples/counter/app.json`) und `tools/pack-app.sh`: baut und packt `<id>-<version>.spore` mit dem `spore`-Werkzeug aus dem OS-Repo.
- `include/mosscode.h`: UI, Ereignisse, Mitteilungen, Key/Value-Speicher, Zeit, Log.
- `lib/mosscode_rt.c`: Mini-Laufzeit ohne libc (memcpy, memset, strlen, mc_itoa, mc_strlcat).
- `tools/build-app.sh`: baut mit clang + wasm-ld, 64 KiB Speicher, 8 KiB Stack.
- Beispiel `examples/counter` (`org.mosscode.counter`), erste App im Store-Katalog.

## Offene Aufgaben
- `spore new` (Vorlage), `spore run` (Simulator mit der App), `spore push` (aufs Gerät im Entwicklermodus).
- Simulator für App-Entwickler (OS-Simulator mit geladener .wasm-Datei).
- Weitere Importe: Frontlicht, Systeminfo, Voll-Refresh, Netz, Mesh.
- Rust-Bindings.

## Entscheidungen
- Das `spore`-Werkzeug liegt im OS-Repo (`mosscode/tools/spore`), weil es denselben Formatcode wie das Gerät nutzt; das SDK ruft es nur auf.
- Kein WASI und keine libc: kleinere Module, keine Abhängigkeit vom WASI-SDK; was Apps brauchen, liefert die Mini-Laufzeit.
- ABI-Werte (Fehlercodes, Widget- und Ereignisarten) sind fest und gleich zu den Werten im OS.

## Bekannte Probleme
- Kein Test im SDK selbst; geprüft wird das Beispiel im OS (Simulator-Demo, Sandbox-Tests).

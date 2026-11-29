# STATUS – Mosscode SDK

## Aktueller Stand
- Version 0.5.0: Beispiel `examples/radiolog` (`org.mosscode.radiolog`, „Funkbuch“) nutzt die Mesh- und Funk-Importe; im OS-Simulator mit Echo-Partner geprüft (installieren, Rechte, Anzeige).
- Header für Gate-ABI 0.8 (mosscode v0.20.0): Frontlicht, Voll-Refresh, Systeminfo, Akku, Wecker und Timer, Mesh (MeshCore: Kontakte, Nachrichten, Kanäle, Senden) und Funkeinstellungen lesen. Strukturgrößen per `_Static_assert` festgelegt (dieselben Zahlen prüft das OS). Ältere Apps (`os_min` 0.1/0.4) laufen unverändert.
- Header für Gate-ABI 0.10 (noch nicht committet): neue Widgets Karte, Sprechblase, Auswahlleiste, Chips, Trenner, Bild „moos“, QR-Code (`MC_UI_QR`), Listen als Karten mit zweiter Zeile und Zähler, Import `mc_ui_set_icon` und Symbole `MC_ICON_*`. Apps, die das nutzen, brauchen `os_min` "0.10".
- Gate-ABI 0.4 (mosscode v0.15.0): Dateien (`mc_fs_*`, Recht `SD`) und Seiten-Widget `MC_UI_PAGE`.
- Beispiel `examples/reader` (`org.mosscode.reader`, 1.1.0): Leser für `.txt` aus `/books`, große Schrift (Standard) umschaltbar.
- Manifest `app.json` (Beispiel `examples/counter/app.json`) und `tools/pack-app.sh`: baut und packt `<id>-<version>.spore` mit dem `spore`-Werkzeug aus dem OS-Repo.
- `include/mosscode.h`: UI, Ereignisse, Mitteilungen, Key/Value-Speicher, Zeit, Log.
- `lib/mosscode_rt.c`: Mini-Laufzeit ohne libc (memcpy, memset, strlen, mc_itoa, mc_strlcat).
- `tools/build-app.sh`: baut mit clang + wasm-ld, 64 KiB Speicher, 8 KiB Stack.
- Beispiel `examples/counter` (`org.mosscode.counter`), erste App im Store-Katalog.

## Offene Aufgaben
- `spore new` (Vorlage), `spore run` (Simulator mit der App), `spore push` (aufs Gerät im Entwicklermodus).
- Simulator für App-Entwickler (OS-Simulator mit geladener .wasm-Datei).
- Weitere Importe: Netz (WLAN, Welle 2), Store.
- Rust-Bindings.

## Entscheidungen
- Das `spore`-Werkzeug liegt im OS-Repo (`mosscode/tools/spore`), weil es denselben Formatcode wie das Gerät nutzt; das SDK ruft es nur auf.
- Kein WASI und keine libc: kleinere Module, keine Abhängigkeit vom WASI-SDK; was Apps brauchen, liefert die Mini-Laufzeit.
- ABI-Werte (Fehlercodes, Widget- und Ereignisarten) sind fest und gleich zu den Werten im OS.

## Bekannte Probleme
- Kein Test im SDK selbst; geprüft wird das Beispiel im OS (Simulator-Demo, Sandbox-Tests).

# STATUS – Mosscode SDK

## Aktueller Stand
- Header für Gate-ABI 0.12 (mosscode v0.24.0): eigenes Bild über den ganzen Bildschirm (`mc_canvas_show/draw/fill/flush`, Recht `CANVAS`, Ereignis `MC_UI_EV_TAP`) und Dateien im Paket (`mc_asset_read/size`, frei). Liste der Symbole für `icon` in der README vervollständigt.
- Beispiel `examples/namebadge` (`org.mosscode.namebadge`, „40C3_Namebadge“, 1.1.0: jedes Teil auch „nichts“): Namensschild im Stil des 40C3 „Model Citizens“ (Citizen aus Kopf, Augen, Nase, Mund, Körper; „HELLO my name is“; Name), Editor auf dem Canvas, Name über die OS-Tastatur. Assets aus dem 40C3-Designpaket (CC0, Schriften OFL/MIT) mit `tools/gen_assets.py`, Vorschau mit `tools/preview.py`. Im OS-Simulator geprüft (Demo-Katalog, Bilder 46–50).
- Version 0.5.0: Beispiel `examples/radiolog` (`org.mosscode.radiolog`, „Funkbuch“) nutzt die Mesh- und Funk-Importe; im OS-Simulator mit Echo-Partner geprüft (installieren, Rechte, Anzeige).
- Header für Gate-ABI 0.8 (mosscode v0.20.0): Frontlicht, Voll-Refresh, Systeminfo, Akku, Wecker und Timer, Mesh (MeshCore: Kontakte, Nachrichten, Kanäle, Senden) und Funkeinstellungen lesen. Strukturgrößen per `_Static_assert` festgelegt (dieselben Zahlen prüft das OS). Ältere Apps (`os_min` 0.1/0.4) laufen unverändert.
- Header für Gate-ABI 0.10 (mosscode v0.22.0): neue Widgets Karte, Sprechblase, Auswahlleiste, Chips, Trenner, Bild „moos“, QR-Code (`MC_UI_QR`), Listen als Karten mit zweiter Zeile und Zähler, Import `mc_ui_set_icon` und Symbole `MC_ICON_*`. Apps, die das nutzen, brauchen `os_min` "0.10".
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
- Namensschild: Teile und Schriften werden vorab gerastert (Teile lauflängenkodiert in 4 Stufen, Schriften als 1-Bit-Bitmaps) und als Assets mitgeliefert. Grund: kein SVG- oder TrueType-Renderer in 64 KiB, und die Daten passen nicht in den linearen Speicher. Die App setzt den Avatar in Streifen von 20 Zeilen zusammen.
- Das `spore`-Werkzeug liegt im OS-Repo (`mosscode/tools/spore`), weil es denselben Formatcode wie das Gerät nutzt; das SDK ruft es nur auf.
- Kein WASI und keine libc: kleinere Module, keine Abhängigkeit vom WASI-SDK; was Apps brauchen, liefert die Mini-Laufzeit.
- ABI-Werte (Fehlercodes, Widget- und Ereignisarten) sind fest und gleich zu den Werten im OS.

## Bekannte Probleme
- Kein Test im SDK selbst; geprüft wird das Beispiel im OS (Simulator-Demo, Sandbox-Tests).

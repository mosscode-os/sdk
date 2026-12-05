# STATUS – Mosscode SDK

## Aktueller Stand
- Version 0.17.0 (für mosscode 0.38.0, Gate-ABI 0.23): Header mit Netz (`mc_net_*`, Recht `NET` für `mc_net_get`), OS-Updates (`mc_ota_*`) und `mc_store_refresh`. Rust: Crate `rust/mosscode` (rohe Importe aus `rust/gen_sys.py`, sichere Schicht, `app!`-Makro), Beispiel `rust/examples/zaehler`, `tools/build-rust-app.sh` (Ziel `wasm32v1-none`); `run-app.sh`, `push-app.sh`, `pack-app.sh` erkennen Rust-Crates; `tools/test.sh` prüft die Importe und baut das Beispiel (nur `app_main` und `memory` exportiert, keine Startfunktion).
- Version 0.16.0 (für mosscode 0.37.0, Gate-ABI 0.22): Header mit `mc_text_n` (Mehrzahl), `mc_fs_usage` und Feld `data_kib` (Datenquote), `mc_time_set`, Energie (`mc_power_set_idle/_sleep/_off`), `mc_radio_set`, Entwicklermodus, Store (`mc_store_*`, `mc_store_entry_t` mit `prev_version`), Sprachen und Tastaturen (`mc_lang_info/_set`, `mc_kbd_info/_set_active`), Anzeige (`mc_display_info/_set_mode/_set_crisp`); Größen per `_Static_assert`. Werkzeuge: `tools/new-app.sh` (Vorlage in `template/`), `tools/run-app.sh` (Simulator mit der App, Entwicklermodus, braucht `mc_sim --devmode --open`), `tools/push-app.sh` (entpackt auf eine eingehängte Karte); `tools/test.sh` baut eine App aus der Vorlage.
- Version 0.15.0 (für mosscode v0.36.0, Gate-ABI 0.21): Bilder (`MC_UI_IMAGE` mit `asset:`/`file:`, Import `mc_ui_set_image`, `MC_IMAGE_MAX_W/H`) und das Werkzeug `tools/mci.py` (PNG/PGM → `.mci`, ohne Zusatzpakete), Tab-Leiste `MC_UI_TABS` (20), 31 Mesh-Importe aus Gate 0.9–0.11 und 0.21 (Nachrichtendetails, Kontakte, Kanal-Einstellungen mit Bereich, Einstellungen, Ping/Trace, Anmelden, Abfragen mit Nachbarn und Zugriffsliste, Konsole, Export/Import) mit Strukturen und `_Static_assert`, `mc_time_from_epoch`. Apps damit brauchen `os_min` "0.21".
- Version 0.14.0 (für mosscode v0.35.0, Gate-ABI 0.20): Widget `MC_UI_TEXTAREA` (19), mehrzeiliges Eingabefeld bis `MC_UI_TEXTAREA_MAX_CHARS` (500) Zeichen, Puffer `MC_UI_TEXTAREA_BUF`; keine neuen Importe. Apps damit brauchen `os_min` "0.20".
- Version 0.13.0 (für mosscode v0.34.0, Gate-ABI 0.19): NDEF-Hilfen `include/mosscode_ndef.h` + `lib/mosscode_ndef.c` (lesen und bauen: Text, Link, vCard mit `mc_ndef_vcard_get`/`mc_ndef_add_vcard`, beliebige MIME-Datensätze), ohne libc, von `build-app.sh` immer mitgebaut (ungenutzt fällt es weg: der Zähler bleibt byteidentisch). Erster SDK-Test: `tools/test.sh` (Host mit ASan/UBSan, dieselben Fälle wie `mc_ndef` im OS, plus WASM-Build). `MC_ALARM_ONCE`: ein Wecker ohne Tage klingelt ab OS 0.34 einmal.
- Version 0.12.0 (für mosscode v0.33.0, Gate-ABI 0.19): NFC. Importe `mc_nfc_status`, `_scan`, `_ndef_read`, `_ndef_write`, `_block_read`, `_block_write`, `_emulate`, `_emulate_stop` (Recht `NFC`), Strukturen `mc_nfc_tag_t` (48 Byte), `mc_nfc_key_t`, `mc_nfc_status_t` (je 8 Byte) mit `_Static_assert`; der Header beschreibt das NDEF-Format an einem Beispiel. README: Regel „NFC“, `os_min` "0.19".
- Version 0.11.0 (für mosscode v0.32.0, Gate-ABI 0.18): `mc_radio_t.managed` – der Funk gehört gerade einer anderen App (Meshtastic), Ändern geht dann nur dort. Größe von `mc_radio_t` unverändert (24 Byte). Die Meshtastic-Funktionen des Gates sind nur für C-Apps und daher nicht im SDK.
- Version 0.10.2: `tools/pack-app.sh` packt auch Tastaturpakete (`"type": "keyboard"`).
- Version 0.10.1: `tools/pack-app.sh` packt auch Sprachpakete (`"type": "lang"`: nur `app.json` und `assets/`, kein Modul).
- Version 0.10.0 (für mosscode v0.27.0, Gate-ABI 0.14): Sprachen. Importe `mc_lang_get` und `mc_text` (Texte aus `assets/strings.txt` je Sprache, vorher aus einem Sprachpaket), Helfer `mc_tr` (wechselnde Puffer) und `mc_text_fmt` (Platzhalter `{1}`–`{9}`) in der Mini-Laufzeit; `app.json`-Feld `i18n` für Namen und Beschreibungen. README beschreibt beides.
- Version 0.9.0: Die Beispiel-Apps sind in eigene Repos gezogen (mit Historie): `counter`, `reader`, `radiolog`, `40c3-namebadge`. Die README verweist auf sie, die Befehle nehmen den Zähler aus `../apps/counter`.
- Header für Gate-ABI 0.12 (mosscode v0.24.0): eigenes Bild über den ganzen Bildschirm (`mc_canvas_show/draw/fill/flush`, Recht `CANVAS`, Ereignis `MC_UI_EV_TAP`) und Dateien im Paket (`mc_asset_read/size`, frei). Liste der Symbole für `icon` in der README vervollständigt.
- Header für Gate-ABI 0.8 (mosscode v0.20.0): Frontlicht, Voll-Refresh, Systeminfo, Akku, Wecker und Timer, Mesh (MeshCore: Kontakte, Nachrichten, Kanäle, Senden) und Funkeinstellungen lesen. Strukturgrößen per `_Static_assert` festgelegt (dieselben Zahlen prüft das OS). Ältere Apps (`os_min` 0.1/0.4) laufen unverändert.
- Header für Gate-ABI 0.10 (mosscode v0.22.0): neue Widgets Karte, Sprechblase, Auswahlleiste, Chips, Trenner, Bild „moos“, QR-Code (`MC_UI_QR`), Listen als Karten mit zweiter Zeile und Zähler, Import `mc_ui_set_icon` und Symbole `MC_ICON_*`. Apps, die das nutzen, brauchen `os_min` "0.10".
- Gate-ABI 0.4 (mosscode v0.15.0): Dateien (`mc_fs_*`, Recht `SD`) und Seiten-Widget `MC_UI_PAGE`.
- Manifest `app.json` und `tools/pack-app.sh`: baut und packt `<id>-<version>.spore` mit dem `spore`-Werkzeug aus dem OS-Repo.
- `include/mosscode.h`: UI, Ereignisse, Mitteilungen, Key/Value-Speicher, Zeit, Log.
- `lib/mosscode_rt.c`: Mini-Laufzeit ohne libc (memcpy, memset, strlen, mc_itoa, mc_strlcat).
- `tools/build-app.sh`: baut mit clang + wasm-ld, 64 KiB Speicher, 8 KiB Stack.

## Offene Aufgaben
- `push-app.sh` direkt aufs Gerät (USB oder WLAN) statt über die Karte.
- Rust: sichere Hüllen für weitere Bereiche (Dateien, Mesh, NFC, Canvas); bisher nur über `mosscode::sys`.

## Entscheidungen
- Rust-Apps für das Ziel `wasm32v1-none` (03.12.2026): `wasm32-unknown-unknown` erzeugt seit Rust 1.82 Referenztypen und weitere Erweiterungen, die der WAMR-Interpreter des OS nicht eingeschaltet hat. Die rohen Importe entstehen aus `mosscode.h`, damit C und Rust nicht auseinanderlaufen.
- Vorlage und Werkzeuge als Skripte im SDK (`new-app.sh`, `run-app.sh`, `push-app.sh`) statt als Befehle des `spore`-Werkzeugs im OS-Repo: Die Vorlage gehört zum SDK, und `spore` bleibt beim Paketformat.
- Apps in eigenen Repos statt `examples/`: App-Änderungen brauchen kein SDK-Release mehr, und das SDK bleibt frei von Assets.
- Namensschild (jetzt Repo `40c3-namebadge`): Teile und Schriften werden vorab gerastert (Teile lauflängenkodiert in 4 Stufen, Schriften als 1-Bit-Bitmaps) und als Assets mitgeliefert. Grund: kein SVG- oder TrueType-Renderer in 64 KiB, und die Daten passen nicht in den linearen Speicher. Die App setzt den Avatar in Streifen von 20 Zeilen zusammen.
- Das `spore`-Werkzeug liegt im OS-Repo (`mosscode/tools/spore`), weil es denselben Formatcode wie das Gerät nutzt; das SDK ruft es nur auf.
- Kein WASI und keine libc: kleinere Module, keine Abhängigkeit vom WASI-SDK; was Apps brauchen, liefert die Mini-Laufzeit.
- ABI-Werte (Fehlercodes, Widget- und Ereignisarten) sind fest und gleich zu den Werten im OS.

## Bekannte Probleme
- Kein Test im SDK selbst; geprüft wird das Beispiel im OS (Simulator-Demo, Sandbox-Tests).

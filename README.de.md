# Mosscode SDK

[English](README.md) · **Deutsch**

> [!WARNING]
> **Noch nie auf echter Hardware getestet.** Mosscode lief bisher nur im Simulator auf dem PC und in Host-Tests. Die Treiber für das M5Stack PaperMono (E-Paper, Touch, LoRa, NFC, Energie) liefen noch auf keinem echten Gerät; die Inbetriebnahme beginnt Mitte Dezember 2026. Flashen kann fehlschlagen oder das Gerät in einen Zustand bringen, der eine Wiederherstellung braucht. Nutzung auf eigene Gefahr.

Baukasten für WebAssembly-Apps („Sporen“) für [Mosscode](https://github.com/mosscode-os/mosscode), das Betriebssystem für das M5Stack PaperMono.

Apps sind freistehendes C (ohne libc), kompiliert nach wasm32. Sie laufen im OS in einer Sandbox (WAMR) und sprechen nur über die Funktionen aus [`include/mosscode.h`](include/mosscode.h) mit dem System. Jeder Aufruf wird gegen die Rechte (Capabilities) im Manifest der App geprüft, jeder Zeiger gegen den Speicher der App.

## Voraussetzungen

clang mit dem Ziel `wasm32` und `wasm-ld` (LLVM lld). Ein WASI-SDK wird nicht gebraucht.

```sh
clang --print-targets | grep wasm32
```

## Neue App

```sh
tools/new-app.sh org.example.hallo hallo   # Vorlage: app.json, app.c, assets/strings.txt
tools/run-app.sh hallo                     # bauen und im Simulator starten
tools/push-app.sh hallo /media/$USER/SD    # entpackt auf eine microSD-Karte (Entwicklermodus)
```

`run-app.sh` legt die App entpackt auf eine simulierte Karte (`hallo/build/sd`, bleibt mit dem Datenordner zwischen den Läufen erhalten), schaltet im Simulator den Entwicklermodus ein und öffnet die App; weitere Optionen gehen an den Simulator (`--lang en`, `--headless --screenshot bild.bmp`). Der Simulator kommt aus dem Host-Build von mosscode (`../mosscode/build-host/mc_sim`, oder `MC_SIM` setzen). `push-app.sh` kopiert die App nach `/apps/<id>/` auf eine eingehängte Karte; auf dem Gerät lädt sie, sobald der Entwicklermodus an ist.

## Apps in Rust

Der Crate [`rust/mosscode`](rust/mosscode) (`no_std`, ohne Allokator) bringt alle Funktionen des Headers als rohe Deklarationen (`mosscode::sys`, erzeugt von `rust/gen_sys.py` aus `mosscode.h`) und eine sichere Schicht für das Übliche: `ui::add/set_text/set_value/next_event`, `log`, `notify`, `kv_get/kv_set`, `local_time`, `text`/`text_n` (Mehrzahl), `format` (Platzhalter `{1}`–`{9}`), Texte in festen Puffern (`Text<N>`, auch `core::fmt::Write`). `mosscode::app!(main)` exportiert `app_main`; eine Panik beendet die App mit einem Trap. Beispiel: [`rust/examples/zaehler`](rust/examples/zaehler).

```sh
tools/build-rust-app.sh rust/examples/zaehler build/zaehler.wasm
tools/run-app.sh rust/examples/zaehler       # erkennt Cargo.toml
tools/pack-app.sh rust/examples/zaehler build/
```

Gebaut wird für das Ziel `wasm32v1-none` (WebAssembly 1.0 ohne die neueren Erweiterungen, die der Interpreter des OS nicht kennt; Arch: Paket `rust-wasm`, sonst `rustup target add wasm32v1-none`). Es gelten dieselben Regeln wie für C: 64 KiB Speicher, 8 KiB Stack, kein Heap; `Cargo.toml` mit `crate-type = ["cdylib"]`, `panic = "abort"`.

## App bauen

Die Beispiel-Apps liegen in eigenen Repos (siehe [Apps](#apps)); die Befehle unten nehmen den Zähler aus einem Arbeitsordner mit `sdk/` und `apps/counter/` (`../apps/counter`).

```sh
tools/build-app.sh build/counter.wasm ../apps/counter/counter.c
```

## Paket bauen

Eine App wird als `<id>-<version>.spore` verteilt: ein ZIP (ohne Kompression) mit `app.json`, dem Modul und optional Dateien aus `assets/`. Das Werkzeug `spore` gehört zum OS (es nutzt denselben Formatcode wie das Gerät) und entsteht beim Host-Build von mosscode:

```sh
(cd ../mosscode && cmake -S host -B build-host && cmake --build build-host --target spore)
tools/pack-app.sh ../apps/counter build/   # -> build/org.mosscode.counter-1.0.0.spore
```

`app.json` beschreibt die App:

| Feld | Pflicht | Inhalt |
| --- | --- | --- |
| `id` | ja | umgekehrter Domainname, `[a-z0-9._-]`, nicht `os.` |
| `name` | ja | Anzeigename |
| `version` | ja | `MAJOR.MINOR.PATCH` |
| `os_min` | ja | kleinste Gate-ABI, z. B. `"0.1"` |
| `psram_kib` | ja | Speicherquote (Modul + 64 KiB linearer Speicher), 16–4096 |
| `caps` | nein | Rechte, z. B. `["NOTIFY"]` |
| `data_kib` | nein | Platz für den Datenordner auf der SD-Karte in KiB, Standard 65536 (64 MiB), höchstens 4 GiB (ab OS 0.37) |
| `entry` | nein | Modul im Paket, Standard `app.wasm` |
| `icon` | nein | `list`, `settings`, `home`, `image`, `mail`, `bell`, `edit`, `wifi`, `gps`, `call`, `folder`, `refresh`, `file`, `clock`, `book`, `sliders`, `tower`, `smile`, `comment`, `user`, `search`, `seedling`, `leaf`, `info`, `star`, `lock` |
| `category`, `description` | nein | für den Store |
| `i18n` | nein | Name und Beschreibung in anderen Sprachen, z. B. `{"en": {"name": "Counter", "description": "…"}}` (ab Gate-ABI 0.14) |

Zum Ausprobieren im Simulator: `tools/run-app.sh ../apps/counter` (siehe [Neue App](#neue-app)).

In den Store kommen Apps über den Katalog [mosscode-os/spores](https://github.com/mosscode-os/spores), der sie signiert. Vor dem Installieren zeigt der Store die Rechte der App als Sätze (Bilder aus dem Simulator, deutsche Oberfläche):

<table>
<tr><td align="center"><img src="docs/images/08-store-details.png" width="200" alt="Store: Details"><br>Store: Details</td><td align="center"><img src="docs/images/09-store-rechte.png" width="200" alt="Store: Rechte beim Installieren"><br>Store: Rechte beim Installieren</td></tr>
</table>

Eine App exportiert genau eine Funktion:

```c
#include "mosscode.h"

MC_APP_MAIN
{
    mc_ui_id_t label;
    if (mc_ui_add(MC_UI_ROOT, MC_UI_HEADING, "Hallo", &label) != MC_OK) {
        return MC_OK; /* kein Display */
    }
    for (;;) {
        mc_ui_event_t ev;
        if (mc_ui_next_event(&ev, MC_UI_WAIT_FOREVER) != MC_OK || ev.kind == MC_UI_EV_QUIT) {
            return MC_OK;
        }
    }
}
```

## Regeln

- **Speicher:** ein 64-KiB-Block, davon 8 KiB Stack. Es gibt keinen Heap; Daten in globalen oder lokalen Variablen halten.
- **Oberfläche:** ein Widget-Baum (Text, Überschrift, Button, Schalter, Liste, Fortschritt, Regler, große Anzeige, Eingabefeld). Das OS zeichnet und steuert den E-Paper-Refresh; nur die Vordergrund-App ist sichtbar.
- **Ereignisse** holt die App mit `mc_ui_next_event` ab. Auf `MC_UI_EV_QUIT` soll sie zügig aus `app_main` zurückkehren.
- **Ohne Display** liefern UI-Funktionen `MC_ERR_NOT_SUPPORTED`; die App soll dann sinnvoll weiterarbeiten oder enden.
- **Speichern** über den eigenen Key/Value-Speicher (`mc_kv_get`/`mc_kv_set`, Schlüssel 1–15 Zeichen).
- **Dateien** (ab Gate-ABI 0.4, Recht `SD`): eigener Ordner auf der SD-Karte (`MC_FS_DATA`, lesen und schreiben, wird mit der App gelöscht) und der gemeinsame Bücherordner `/books` (`MC_FS_BOOKS`, nur lesen): `mc_fs_read`, `mc_fs_size`, `mc_fs_list`, `mc_fs_write`, `mc_fs_remove`.
- **Lesen:** Das Widget `MC_UI_PAGE` füllt den Rest der Seite mit Text und meldet über `mc_ui_get_value`, wie viele Bytes darauf passen; ein Tipp liefert die x-Position in Prozent.
- **Dateien im Paket** (ab Gate-ABI 0.12, frei): was die App in `assets/` mitbringt, nur lesen: `mc_asset_read`, `mc_asset_size` (Name wie im Paket, ohne `assets/`). Im Entwicklermodus liest eine entpackte App aus dem Ordner `assets/` neben `app.json`.
- **Eigenes Bild** (ab Gate-ABI 0.12, Recht `CANVAS`): Statt der Widget-Seite zeigt `mc_canvas_show(1)` ein eigenes Bild über den ganzen Bildschirm (480 × 800, Hochformat, 4 Graustufen, ohne Statusleiste). Gezeichnet wird mit `mc_canvas_draw` (2 Bit pro Pixel, beliebige Rechtecke, auch in Streifen wegen des kleinen Speichers) und `mc_canvas_fill`; `mc_canvas_flush` bringt es auf den Bildschirm, das OS wählt den Refresh. Ein Tipp kommt als `MC_UI_EV_TAP` (Wert `x << 16 | y`). Langes Drücken führt immer zum Start. Im Ruhezustand bleibt das Bild stehen.
- **System** (ab Gate-ABI 0.8): Frontlicht (`mc_frontlight_*`, Recht `FRONTLIGHT`), Voll-Refresh (`mc_display_full_refresh`, `EPD_REFRESH`), Systeminfo (`mc_sysinfo`, `SYSTEM`), Akku und Ruhezustand (`mc_power_info`, frei).
- **Wecker und Timer** (ab 0.8, Recht `NOTIFY`): vier gemeinsame Weckzeiten (`mc_alarm_get/set`) und ein Countdown (`mc_timer_start/stop/left`); das OS klingelt und zeigt den Hinweis.
- **Mesh** (ab 0.8): der MeshCore-Knoten des OS. Lesen mit `LORA_RX` (`mc_mesh_info`, `_contact`, `_message`, `_channel`), Senden, Name, Advert, Kanäle anlegen/entfernen und Kontakte vergessen mit `LORA_TX`. Neue Nachrichten erkennt eine App an `newest` in `mc_mesh_info` (abfragen, z. B. sekündlich). Funkeinstellungen lesen: `mc_radio_get` (frei).
- **Sprachen** (ab Gate-ABI 0.14, frei): Deutsch und Englisch sind im OS, weitere Sprachen kommen als Sprachpakete aus dem Store. Die App bringt ihre Texte in `assets/strings.txt` mit, je Sprache ein Abschnitt (`[de]`, `[en]`, …) mit Zeilen `schlüssel=Text` (Escapes `\n` und `\\`, Platzhalter `{1}`–`{9}` statt printf, in jeder Sprache dieselben; `spore pack` prüft das). `mc_text` (bzw. `mc_tr` mit wechselnden Puffern) liefert den Text in der aktiven Sprache: erst aus einem Sprachpaket, dann aus `strings.txt` (aktive Sprache, Englisch, Deutsch), sonst den Schlüssel. `mc_text_fmt` setzt die Platzhalter ein, `mc_lang_get` nennt den Sprachcode. Wechselt die Sprache, beendet das OS die App und startet sie neu.
- **NFC** (ab Gate-ABI 0.19, Recht `NFC`): Karten und Anhänger lesen und beschreiben, oder das Gerät selbst als Anhänger (NTAG215), den ein Telefon liest. `mc_nfc_scan` wartet auf eine Karte und merkt sie sich als aktuelle Karte der App; `mc_nfc_ndef_read`/`_write` lesen und schreiben ihre NDEF-Nachricht (Datensätze ohne TLV, siehe Header), `mc_nfc_block_read`/`_write` einzelne Blöcke (MIFARE Classic mit Schlüssel; Blöcke, die die Karte sperren könnten, lehnt das OS ab). `mc_nfc_emulate` startet die Nachahmung mit einer NDEF-Nachricht, `mc_nfc_emulate_stop` beendet sie (sonst endet sie mit der App); `mc_nfc_status` sagt, ob das Gerät NFC hat und wie oft die nachgeahmte Karte gelesen wurde.
- **NDEF-Hilfen** (`#include "mosscode_ndef.h"`, ab SDK 0.13.0): Nachrichten lesen (`mc_ndef_next`, `mc_ndef_kind`, `mc_ndef_text`, `mc_ndef_uri`, `mc_ndef_vcard_get` für `FN`, `TEL`, `EMAIL` …) und bauen (`mc_ndef_writer_init`, `mc_ndef_add_text`, `mc_ndef_add_uri`, `mc_ndef_add_vcard`, `mc_ndef_add_mime`, `mc_ndef_add`). Reiner Code ohne OS-Aufruf und ohne Recht, mit denselben Namen wie die OS-Bibliothek `mc_ndef`. `build-app.sh` baut ihn immer mit; was eine App nicht nutzt, wirft der Linker weg. `tools/test.sh` prüft die Hilfen.
- **Strukturen** kopiert das OS byteweise; ihre Größen sind Teil des ABI und werden im Header mit `_Static_assert` geprüft.
- **Kein Code vor `app_main`:** Module mit WASM-Startfunktion oder den Exporten `__wasm_call_ctors`, `__post_instantiate`, `_initialize` lehnt das OS ab (sie liefen, bevor das OS die App beenden kann). `build-app.sh` erzeugt keine davon; Konstruktoren gibt es daher nicht.
- **Gate-ABI:** `os_min` in `app.json` muss die kleinste Version nennen, deren Funktionen die App nutzt (Dateien und Seite: `"0.4"`, System, Wecker, Mesh: `"0.8"`, Widgets aus 0.10: `"0.10"`, Bild und Dateien im Paket: `"0.12"`, Sprachen: `"0.14"`, NFC: `"0.19"`, mehrzeiliges Eingabefeld `MC_UI_TEXTAREA`: `"0.20"`, Bilder aus Dateien, `mc_ui_set_image`, Tab-Leiste `MC_UI_TABS` und die erweiterten Mesh-Funktionen: `"0.21"`, Mehrzahl, Datenquote, Uhrzeit stellen und die System- und Store-Funktionen: `"0.22"`, Netz und OS-Updates: `"0.23"`).
- **Bilder** (ab Gate-ABI 0.21): `MC_UI_IMAGE` zeigt eine `.mci`-Datei aus dem Paket (`"asset:logo.mci"`, Datei in `assets/`) oder aus dem Datenordner (`"file:foto.mci"`, Recht `SD`). Das OS lädt die Datei selbst, große Bilder brauchen also keinen Platz im Speicher der App. Mit leerem Text entsteht ein leeres Bild, das `mc_ui_set_image` mit Pixeln wie beim Canvas füllt (gut für kleine, selbst gezeichnete Bilder). Höchstens 448 × 800 Pixel, vier Graustufen. Eine `.mci` macht `tools/mci.py` aus PNG oder PGM (ohne Zusatzpakete; skaliert mit `--width`/`--height`, rastert die Graustufen, `--no-dither` für Zeichnungen):

  ```sh
  tools/mci.py logo.png ../apps/meine-app/assets/logo.mci --width 200
  ```
- **Mehrzahl** (ab Gate-ABI 0.22, frei): `mc_text_n("treffer", n, buf, size)` sucht `treffer.<Form>` und fällt auf `treffer.other` zurück. In `strings.txt` reichen für Deutsch und Englisch `treffer.one` und `treffer.other`; Sprachpakete ergänzen `treffer.few`, `treffer.many` usw., wo ihre Sprache sie braucht (Polnisch: 2 few, 5 many; Französisch zählt 0 wie 1).
- **Datenquote** (ab OS 0.37): Alle Dateien im eigenen Ordner zusammen dürfen `data_kib` aus `app.json` belegen (Standard 64 MiB). Darüber hinaus liefert `mc_fs_write` `MC_ERR_QUOTA`; ersetzt eine Datei eine alte, zählt nur ihre neue Größe. `mc_fs_usage` (ab Gate-ABI 0.22, Recht `SD`) nennt Verbrauch und Quote in KiB.
- **System und Store** (ab Gate-ABI 0.22): Uhrzeit stellen (`mc_time_set`), Ruhezustand und Ausschalten (`mc_power_set_idle`, `_sleep`, `_off`), Funk einstellen (`mc_radio_set`), Entwicklermodus (`mc_devmode_get/set`), Sprache und Tastaturen (`mc_lang_info/set`, `mc_kbd_info/set_active`), Anzeige (`mc_display_info`, `mc_display_set_mode`, `mc_display_set_crisp`) brauchen `SYSTEM` (Lesen von Sprachen, Tastaturen und Anzeige ist frei); der Store (`mc_store_load`, `_entry`, `_installed`, `_install`, `_remove`, `_rollback`) braucht `INSTALL`. Damit lassen sich Einstellungs- oder Store-Apps als WebAssembly schreiben.
- **Netz** (ab Gate-ABI 0.23): `mc_net_get(url, buf, size)` lädt `https://` oder `http://` in den Speicher der App (Recht `NET`, höchstens so viel wie in den Puffer passt, blockiert bis fertig). `mc_net_info` (frei) zeigt WLAN-Zustand, Netz und IP. WLAN schalten, Netze suchen und wählen (`mc_net_set_enabled`, `mc_net_scan`, `mc_net_connect`, `mc_net_forget`) und OS-Updates (`mc_ota_info`, `_check`, `_install`, `_restart`) brauchen `SYSTEM`; `mc_store_refresh` lädt den Store-Katalog aus dem Netz (`INSTALL`).
- **Mesh im Detail** (ab Gate-ABI 0.21, Rechte `LORA_RX`/`LORA_TX`): die Mesh-Funktionen, die bisher nur eingebaute C-Apps hatten: Nachrichtendetails (`mc_mesh_message_ex`, gelesen, löschen, erneut senden), Kontaktdetails und -flags, Kanal-Einstellungen mit Bereich, Blockieren, Einstellungen des Knotens, Ping und Trace, Anmelden an Repeatern und Räumen, Status, Telemetrie, Regionen, Nachbarn, Zugriffsliste, Konsole, Export und Import (`mc_mesh_*` im Header), dazu `mc_time_from_epoch`.

## Apps

Jede App hat ihr eigenes Repo mit `app.json`, Quellen und `build.sh` (findet das SDK in `MOSSCODE_SDK`, in `../sdk` oder in `../../sdk`). Version der App = Version des Repos. Links der Zähler, rechts das Funkbuch:

<table>
<tr><td align="center"><img src="docs/images/11-zaehler-von-sd.png" width="200" alt="Zähler"><br>Zähler</td><td align="center"><img src="docs/images/37-funkbuch.png" width="200" alt="Funkbuch"><br>Funkbuch</td></tr>
</table>

| Repo | Inhalt |
| --- | --- |
| [counter](https://github.com/mosscode-os/counter) | Zähler mit Buttons, Speichern, Mitteilung bei jedem Zehner; erste App im Store, kleinster Einstieg |
| [reader](https://github.com/mosscode-os/reader) | Leser für Textdateien aus `/books`: blättert seitenweise, merkt sich die Stelle je Buch (Gate-ABI 0.4, `SD`); abgelöst durch die eingebaute App `app_reader` |
| [radiolog](https://github.com/mosscode-os/radiolog) | Funkbuch: Funkstatus und die letzten Nachrichten aller Chats und Kanäle des Mesh-Knotens; fragt alle 2 s ab und zeichnet nur bei Änderungen neu (Gate-ABI 0.8, `LORA_RX`/`LORA_TX`) |
| [40c3-namebadge](https://github.com/mosscode-os/40c3-namebadge) | „40C3_Namebadge“: Namensschild im Stil des 40C3 „Model Citizens“; zeichnet sein eigenes Bild aus Teilen und Schriften im Paket (Gate-ABI 0.12, `CANVAS`) |

## Lizenz

MIT, siehe [LICENSE](LICENSE).

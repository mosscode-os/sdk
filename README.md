# Mosscode SDK

Baukasten für WebAssembly-Apps („Sporen“) für [Mosscode](https://github.com/mosscode-os/mosscode), das Betriebssystem für das M5Stack PaperMono.

Apps sind freistehendes C (ohne libc), kompiliert nach wasm32. Sie laufen im OS in einer Sandbox (WAMR) und sprechen nur über die Funktionen aus [`include/mosscode.h`](include/mosscode.h) mit dem System. Jeder Aufruf wird gegen die Rechte (Capabilities) im Manifest der App geprüft, jeder Zeiger gegen den Speicher der App.

## Voraussetzungen

clang mit dem Ziel `wasm32` und `wasm-ld` (LLVM lld). Ein WASI-SDK wird nicht gebraucht.

```sh
clang --print-targets | grep wasm32
```

## App bauen

```sh
tools/build-app.sh build/counter.wasm examples/counter/counter.c
```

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

## Beispiele

| App | Inhalt |
| --- | --- |
| [`examples/counter`](examples/counter/counter.c) | Zähler mit Buttons, Speichern, Mitteilung bei jedem Zehner |

## Lizenz

MIT, siehe [LICENSE](LICENSE).

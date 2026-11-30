# 40C3_Namebadge

Namensschild für den 40C3 „Model Citizens“: oben ein Citizen aus dem Citizen Creator des Kongresses (Kopf, Augen, Nase, Mund, Körper), darunter „HELLO / my name is“ und der Name, in den Farben und Schriften des 40C3-Styleguides, über den ganzen Bildschirm im Hochformat.

- Erster Start: Name eingeben (OS-Tastatur), dann den Citizen zusammenstellen.
- Auf dem Schild: Tippen öffnet die Bearbeitung. Dort ändert ein Tipp auf eine Zeile das Teil (linke Hälfte zurück, rechte vor). Nach dem letzten Teil kommt „nichts“: Dann fehlt dieses Teil, z. B. ein Citizen ohne Nase oder nur ein Kopf ohne Körper. „NAME“ ändert den Namen, „FERTIG“ zeigt das Schild.
- Langes Drücken führt zum Start, das gilt für jedes Canvas. Im Ruhezustand bleibt das Schild stehen.

Die App zeigt zwei Dinge aus Gate-ABI 0.12: ein eigenes Bild über den ganzen Bildschirm (`mc_canvas_*`, Recht `CANVAS`) und Dateien im Paket (`mc_asset_read`, ohne Recht).

## Assets

`assets/` wird mit `tools/gen_assets.py` aus dem Designpaket des 40C3 erzeugt und liegt fertig im Repo. Neu erzeugen geht so (braucht Python 3 mit Pillow und `rsvg-convert`):

```sh
curl -LO https://events.ccc.de/congress/2026/infos/styleguide/40c3-styleguide-full-latest.zip
unzip -d 40c3 40c3-styleguide-full-latest.zip
tools/gen_assets.py 40c3
tools/preview.py vorschau.png --name "Mossi" --all alle-teile.png   # Schild und alle Teile als PNG
```

| Datei | Inhalt |
| --- | --- |
| `citizen.bin` | 45 Teile (7 Körper, 10 Köpfe, 10 Münder, 6 Nasen, 12 Augen) und das 40C3-Logo, lauflängenkodiert in 4 Stufen, schon an ihrer Stelle im 360 × 390 px großen Avatar-Feld |
| `fonts.bin` | Bitmap-Schriften (1 Bit): Jersey 10 in 150/120/96/76/60/48/40 px, Hack Bold 30 px, Hack Regular 20 px |

Farben: Der dunkle Grund des Styleguides (`#031202`) wird Schwarz, die Hauptfarbe (`#75B54B`) Hellgrau und das helle `#DFEED5` Weiß.

Die Positionen der Teile auf der 1000 × 1000-Fläche folgen dem inoffiziellen [Citizen Creator von sebastian-tschen](https://github.com/sebastian-tschen/40c3-citizen-creator) (CC0), damit die Citizens gleich aussehen.

## Lizenzen

- Code: MIT wie das SDK.
- Teile und Logo: 40C3-Designteam, CC0 1.0.
- Schriften: Jersey 10 unter der SIL Open Font License 1.1, Hack unter MIT bzw. der Bitstream Vera License. Die Lizenztexte stecken in `assets/` und damit auch im Paket.

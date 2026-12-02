# Q9 Media-Tools

Die Gruppe `MEDIA/` sammelt die Programme für Ton, Bild und Film. Die Geräte
selbst (Treiber und Deskriptoren) liegen in Q9-Port unter `SCF/`, dort bleibt
auch der Treibertest `sndtest`; nachgebildet werden die Chips vom Emulator
Q9-Flux.

Englische Fassung: [MEDIA_TOOLS.md](MEDIA_TOOLS.md)

## Aktueller Stand

| Tool      | Zweck                                      | Gerät  | Treiber   | Edition |
|-----------|--------------------------------------------|--------|-----------|---------|
| `mp3play` | MP3, WAV und FLAC abspielen                | `/mp3` | `vs1053`  | 5       |
| `modplay` | 4-Kanal-MOD-Dateien abspielen              | `/gus` | `gf1`     | 3       |
| `opmplay` | VGM-Dateien für den YM2151 abspielen       | `/snd` | `ym2151`  | 4       |
| `mixer`   | Lautstärke, Klang und Quellen einstellen   | `/mix` | `lmc1992` | 3       |

Bild: Das Wirtswerkzeug `xiz` listet, prüft und entpackt Hilfe-Bildarchive
(`.xiz`, Bilder zu `.hlp`-Hilfetexten); siehe [`MEDIA/xiz/README_de.md`](../MEDIA/xiz/README_de.md).
Film: noch keine Werkzeuge.

Die Programme sind 68k-Assembler und laufen auf dem Q9-System für 68k. Sie
kamen am 2026-11-29 aus Q9-Port hierher. Seitdem melden sie Fehler selbst auf
der Fehlerausgabe (vorher endeten sie nur mit der Fehlernummer), und ihre
Meldungen sind englisch:

```
mp3play: can't open '/dd/MUSIC/x.mp3' - Error #000:216
mp3play: Error #000:244
```

Der Exit-Code ist weiterhin die Fehlernummer. Die Moduldateien tragen keine
Vorsilbe `Q`, weil kein anderes Kommando diese Namen benutzt; Dateiname und
Modulname sind gleich.

## Quellen

Jede Quelle beginnt mit dem Q9-Forge-Dateikopf und hat zu jeder Funktion einen
Funktionskopf (siehe `CODING_RULES_de.md` in Q9-SDK). Die Namen der Dienste
des Q9-Systems, der Modulattribute, der Zugriffsarten und der Statuscodes der
Sound-Treiber stehen in `MEDIA/media_defs.d` (`Q9CALL`, `Q9_SVC_*`,
`Q9_IO_*`, `Q9_SS_*` …); die Werkzeuge brauchen keine weitere
Definitionsdatei und keine Bibliothek.

## Bauen

Assembliert wird mit `qr68k`, gebunden mit `ql68k`, beide aus der QCC-Kette im
Q9-SDK (`$Q9SDK/macOS/ARM64/CMDS`).

```sh
cd MEDIA
qmake -P AQQ all
```

Bisher ist nur die Konfiguration `AQQ` (macOS arm64, Ziel Q9/68k) definiert
und geprüft. Aus `MEDIA/` heraus landen die Module im `TARGET_OUTPUT_DIR` des
SDK-Profils, beim Bau von oben in `$(Q9SDK)/Q9/68K/CMDS_BY/AQQ`; ein anderes
Ziel gibt `-DTARGET_OUTPUT_DIR=<verzeichnis>` vor. Der Gesamtbau von oben
scheitert derzeit an `SYSTEM/` und `NETWORK/`, weil `qcc` die Option `-I`
nicht kennt; `MEDIA/` lässt sich unabhängig davon bauen.

## Prüfung

- Jede Änderung, die keinen Code ändern soll (Umzug, eigene
  Definitionsdatei, Köpfe und Kommentare), wurde Bit für Bit gegen die vorher
  gebauten Module geprüft.
- Boot-Tests in Q9-Flux (`Q9-Flux-68k/test/expect/`): `test_mp3play_run.exp`,
  `test_modplay_run.exp`, `test_opmplay_run.exp`, `test_mixer_run.exp`, dazu
  `test_media_errors.exp` für die Fehlermeldungen (Gerät fehlt `#000:221`,
  Datei fehlt `#000:216`, lange Namen); mit `Q9_AUDIO=0` laufen sie ohne Ton.

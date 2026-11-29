# Q9 Media-Tools

Die Gruppe `MEDIA/` sammelt die Programme für Ton, Bild und Film. Die Geräte
selbst (Treiber und Deskriptoren) liegen in Q9-Port unter `SCF/`, dort bleibt
auch der Treibertest `sndtest`; nachgebildet werden die Chips vom Emulator
Q9-Flux.

## Aktueller Stand

| Tool      | Zweck                                      | Gerät  | Treiber   | Edition |
|-----------|--------------------------------------------|--------|-----------|---------|
| `mp3play` | MP3, WAV und FLAC abspielen                | `/mp3` | `vs1053`  | 4       |
| `modplay` | 4-Kanal-MOD-Dateien abspielen              | `/gus` | `gf1`     | 2       |
| `opmplay` | VGM-Dateien für den YM2151 abspielen       | `/snd` | `ym2151`  | 3       |
| `mixer`   | Lautstärke, Klang und Quellen einstellen   | `/mix` | `lmc1992` | 2       |

Bild und Film: noch keine Werkzeuge.

Die Programme sind 68k-Assembler im Microware-Stil und laufen unter OS-9/68k
auf dem Q9. Sie kamen am 2026-11-29 unverändert aus Q9-Port hierher; seitdem
melden sie Fehler selbst auf der Fehlerausgabe, vorher endeten sie nur mit dem
Fehlercode:

```
mp3play: kann /dd/MUSIC/x.mp3 nicht oeffnen - Fehler #000:216
mp3play: Fehler #000:244
```

Der Exit-Code ist weiterhin der Fehlercode. Die Moduldateien tragen keine
Vorsilbe `Q`, weil es keine gleichnamigen Microware-Programme gibt; Dateiname
und Modulname sind gleich.

## Bauen

Assembliert wird mit `qr68k`, gebunden mit `ql68k`, beide aus der QCC-Kette im
Q9-SDK (`$Q9SDK/macOS/ARM64/CMDS`). Die Quellen benutzen `<oskdefs.d>` und
werden gegen `sys.l` gebunden; beide kommen aus dem Microware-Baum, auf den
`MWOS_ROOT` zeigen muss (`os9-toolchain.sh` setzt die Variable).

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

- `qr68k`/`ql68k` erzeugen für alle vier Programme dieselben Module wie
  Microwares `r68`/`l68` (bitgleich, vor und nach dem Einbau der
  Fehlermeldungen geprüft).
- Boot-Tests in Q9-Flux (`Q9-Flux-68k/test/expect/`):
  `test_mp3play_run.exp`, `test_modplay_run.exp`, `test_opmplay_run.exp`,
  `test_mixer_run.exp`, dazu `test_media_errors.exp` für die Fehlermeldungen
  (Gerät fehlt `#000:221`, Datei fehlt `#000:216`, lange Namen); mit
  `Q9_AUDIO=0` laufen sie ohne Ton.

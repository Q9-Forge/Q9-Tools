# copy

Kopiert Dateien mit optionaler Rückleseprüfung.

## Aufruf

```text
copy [<opts>] <srcpath> <dstpath>
copy [<opts>] -z[=<path>] <dir>
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-v` | Geschriebene Dateien zurücklesen und byteweise prüfen |
| `-p` | Ausgabe der kopierten Ziel-Dateinamen unterdrücken |
| `-a` | Bei einer `-z`-Liste beim ersten Kopierfehler abbrechen |
| `-r` | Vorhandene Zieldatei überschreiben (Kompatibilitätsoption) |
| `-n` | Neue Zieldatei anlegen (Kompatibilitätsoption) |
| `-b[=]<n>` | Kopierpuffergröße in KB (`1`–`64`, Standard: `4`) |
| `-z=<path>` | Quelldateipfade zeilenweise aus `<path>` lesen und nach `<dir>` kopieren |
| `-z` | Quelldateipfade zeilenweise von der Standardeingabe lesen und nach `<dir>` kopieren |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`copy` kopiert `<srcpath>` nach `<dstpath>` oder überträgt bei Angabe von `-z` alle gelisteten Quelldateien unter ihrem Basisnamen in das Zielverzeichnis `<dir>`.

Mit `-v` wird jede geschriebene Zieldatei zurückgelesen und Byte für Byte mit der Quelldatei verglichen. Sofern `-p` nicht gesetzt ist, gibt `copy` jeden geschriebenen Zielpfad auf der Standardausgabe aus.

## Beispiele

```text
copy startup startup.bak
copy -v -b=16 kernel.bin /h0/Q9Boot
copy -v -a -z=files.lst /dd/CMDS
```

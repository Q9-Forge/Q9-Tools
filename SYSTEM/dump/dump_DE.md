# dump

Gibt den Inhalt einer Datei, eines Geräts oder eines residenten Moduls als Hex-/ASCII-Dump aus.

## Aufruf

```text
dump [<opts>] <path> [<starting offset>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-c` | Alle Zeilen ausgeben, ohne wiederholte identische Zeilen zusammenzufassen |
| `-s` | `<starting offset>` als 256-Byte-Sektornummer interpretieren |
| `-m` | Ein im Speicher geladenes Modul ausgeben |
| `-x` | `<path>` im Ausführungsverzeichnis öffnen |
| `-a` | In der Hilfe aufgeführt; derzeit nicht implementiert |
| `-k` | In der Hilfe aufgeführt; derzeit nicht implementiert |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`dump` liest eine Datei, ein Gerät oder ein residentes Modul (`-m`) und gibt 16 Bytes pro Zeile mit 8-stelligem Hex-Offset, Hex-Werten und druckbaren ASCII-Zeichen aus (nicht druckbare Bytes erscheinen als `.`). Aufeinanderfolgende identische 16-Byte-Zeilen werden als einzelnes `*` zusammengefasst, sofern `-c` nicht angegeben ist.

Ein optionaler `<starting offset>` kann dezimal, hexadezimal (`0x`) oder oktal (`0`) angegeben werden; mit `-s` bezeichnet er eine 256-Byte-Sektornummer statt eines Byte-Offsets. Mit `-x` werden relative Pfade im Ausführungsverzeichnis geöffnet.

## Beispiele

```text
dump /dd/file
dump /dd/file 0x58
dump -c -s /dd/image 2
dump -m init
dump -m init 0x58
```

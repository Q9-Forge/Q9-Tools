# cmp

Vergleicht zwei Dateien byteweise.

## Aufruf

```text
cmp [<opts>] <path1> <path2> [<opts>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-t` | Nur die Anzahl der verglichenen und unterschiedlichen Bytes (hexadezimal) ausgeben |
| `-s` | Stiller Modus; beim ersten Unterschied abbrechen und nur über den Exit-Code melden |
| `-b[=]<size>` | E/A-Puffergröße in KB (`1`–`64`, Standard: `4`) |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`cmp` vergleicht `<path1>` und `<path2>` Byte für Byte. Weichen Inhalt oder Länge voneinander ab, meldet `cmp` `files differ` sowie die hexadezimale Anzahl der unterschiedlichen und verglichenen Bytes, sofern dies nicht durch `-t` oder `-s` unterdrückt wird.

Der Rückgabewert ist `0` bei Übereinstimmung und `1` bei Unterschieden oder Fehlern.

## Beispiele

```text
cmp kernel.old kernel.new
cmp -t image1.bin image2.bin
cmp -s -b=16 copy.bin orig.bin
```

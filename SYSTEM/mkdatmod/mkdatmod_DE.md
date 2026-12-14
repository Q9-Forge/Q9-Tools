# mkdatmod

Verpackt eine Datei in ein Q9-Datenmodul oder entpackt ein Datenmodul wieder in Rohdaten.

## Aufruf

```
mkdatmod [<opts>] <in-file> <out-file>
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-n[=]<name>` | Modulnamen im Header festlegen (Standard: Basisname von `<in-file>`). |
| `-r` | Entpacken: Modulheader, Füllbytes und CRC entfernen und die ursprünglichen Nutzdaten wiederherstellen. |
| `-b[=]<size>[k\|K]` | Größe des Kopierpuffers (aus Kompatibilitätsgründen akzeptiert und ignoriert). |
| `-to[=]<name>` | Zielbetriebssystem: `osk`, `OSK` oder `os9`. |
| `-tp[=]<name>` | Zielprozessor: nur 68k-Familie (z. B. `68k`, `68000`, `020`, `030`, `040`, `060`, `070`, `cpu32`). |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`mkdatmod` verpackt `<in-file>` in ein Q9/68k-Datenmodul in `<out-file>` und berechnet dabei Header-Parität, den auf 16 Byte ausgerichteten Modulnamen, das Präfix aus Datengröße und Signatur, die Ausrichtung auf 16 Byte sowie die abschließende 24-Bit-Modul-CRC. Mit `-r` wird ein Datenmodul geprüft und der ursprüngliche Inhalt nach `<out-file>` entpackt.

## Beispiele

```
mkdatmod config.bin config.mod
mkdatmod -n=fontdata -to=osk -tp=68k font.raw font.mod
mkdatmod -r config.mod config.bin
```

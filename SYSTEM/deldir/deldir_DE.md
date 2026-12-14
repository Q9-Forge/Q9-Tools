# deldir

Löscht ein oder mehrere Verzeichnisse im Q9-System.

## Aufruf

```text
deldir [<opts>] {<dir> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z` | Verzeichnisnamen von der Standardeingabe lesen |
| `-z=<file>` | Verzeichnisnamen aus `<file>` lesen |
| `-x` | Relative Pfade im Ausführungsverzeichnis auflösen |
| `-e` | Aus Kompatibilitätsgründen akzeptiert; Sektor-Überschreiben wird nicht unterstützt |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`deldir` löscht Verzeichnisse, die auf der Befehlszeile angegeben oder zeilenweise über `-z` bzw. `-z=<file>` eingelesen werden. Mit `-x` werden relative Pfade im Ausführungsverzeichnis aufgelöst.

Auf nativen Laufzeitsystemen (wie ARM64) fragt `deldir` bei jedem Verzeichnis mit `Delete, List, or Quit (d, l, or q)` nach und löscht den Inhalt nach Bestätigung rekursiv. `-z=<file>` liest Verzeichnisnamen aus `<file>` und Bestätigungen von der Standardeingabe, während `-z` die Standardeingabe für beides verwendet. Geräte-Wurzelverzeichnisse, Verzeichnis-Symlinks, fehlerhafte oder volle 29-Byte-Verzeichnisnamen sowie Pfade über 24 Ebenen werden abgewiesen; bei Fehlern während des Durchlaufs können bereits bearbeitete Unterelemente gelöscht sein, während das übergeordnete Verzeichnis erhalten bleibt. Auf klassischen Zielen löscht `deldir` nur leere Verzeichnisse, indem es das Verzeichnisattribut entfernt und sie als Datei löscht.

## Beispiele

```text
deldir old_work
deldir -x tmp_bin
deldir -z=dirs.lst
```

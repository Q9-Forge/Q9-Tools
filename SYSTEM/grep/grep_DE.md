# grep

Durchsucht Dateien oder die Standardeingabe nach Zeilen mit passenden Suchmustern.

## Aufruf

```text
grep [<opts>] [<expression>] {[<path>] [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-c` | Nur die Anzahl der passenden Zeilen ausgeben |
| `-i` | Groß- und Kleinschreibung ignorieren |
| `-l` | Nur die Namen der Dateien mit Treffern ausgeben |
| `-n` | Ausgegebenen Zeilen die 1-basierte Zeilennummer voranstellen |
| `-v` | Suche umkehren (nicht passende Zeilen auswählen) |
| `-s` | Jede normale Ausgabe unterdrücken |
| `-m=<num>` | `<num>` nachfolgende Kontextzeilen nach jedem Treffer ausgeben |
| `-e=<expr>` | Suchmuster hinzufügen (insgesamt bis zu 64 Muster) |
| `-f=<file>` | Suchmuster zeilenweise aus `<file>` lesen |
| `-z` | Eingabe-Dateipfade von der Standardeingabe lesen |
| `-z=<file>` | Eingabe-Dateipfade aus `<file>` lesen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`grep` durchsucht die angegebenen Dateien – oder die Standardeingabe, wenn weder Dateioperanden noch eine `-z`-Liste angegeben sind – nach Zeilen, die mindestens eines der Suchmuster als wörtliche Teilzeichenkette enthalten.

Wird weder `-e=<expr>` noch `-f=<file>` verwendet, gilt das erste Argument ohne `-` als Suchausdruck. Mehrere Muster lassen sich durch wiederholtes `-e=<expr>` oder über eine Musterdatei mit `-f=<file>` angeben.

## Beispiele

```text
grep ERROR /dd/system.log
grep -in -m=2 timeout /dd/net.log
grep -e=open -e=close -l /dd/src/main.c /dd/src/io.c
grep -f=patterns.txt -z=files.lst
```

# qe

Bildschirm-Texteditor für das Terminal.

## Aufruf

```text
qe datei
```

## Optionen

Keine. Ohne Dateinamen oder mit mehreren gibt `qe` nur seine Aufrufzeile aus.

## Beschreibung

`qe` bearbeitet eine Textdatei im ganzen Terminal. Eine fehlende Datei wird erst beim Speichern angelegt. Die obere Zeile zeigt die wichtigsten Befehle, die untere Dateiname, Änderungsstand, Zeile, Spalte und `INS`/`OVR`.

Die Bildschirmgröße kommt vom Fenstermanager, sonst per ANSI-Abfrage vom Terminal, sonst aus `TERMROWS`/`TERMCOLS`, sonst 80×24.

## Tasten

| Taste | Wirkung |
|-------|---------|
| Pfeiltasten, Home, End | Cursor bewegen, Zeilenanfang, Zeilenende |
| PageUp/PageDown, `Ctrl-U`/`Ctrl-D` | Seitenweise blättern |
| Insert, `Ctrl-O` | Einfügen/Überschreiben umschalten |
| Backspace, Delete | Zeichen löschen |
| Enter, Tab | Zeile teilen, Tabulator einfügen |
| `Ctrl-L` | Zeilennummern ein/aus |
| `Ctrl-E` | Auswahl starten, festsetzen, aufheben |
| `Ctrl-A` | Alles markieren |
| `Ctrl-K` | Zeilen- oder Spaltenblock auswählen |
| `Ctrl-C`, `Ctrl-X`, `Ctrl-V` | Kopieren, Ausschneiden, Einfügen |
| `Ctrl-S` | Speichern |
| `Ctrl-Q` | Beenden; bei Änderungen zweimal drücken, um sie zu verwerfen |

Eine Maus mit ANSI-Unterstützung setzt den Cursor, markiert und scrollt.

## Hinweise

- Dateien werden byteweise bearbeitet; vorgesehen sind ASCII-Dateien. Umlaute erscheinen erst, wenn Konsole und Schrift sie darstellen.
- Zeilenenden LF, CRLF und CR bleiben erhalten. NUL-Bytes werden abgelehnt.
- Speichern schreibt direkt in die Zieldatei. Von wichtigen Dateien vorher eine Sicherung anlegen.
- Ein einzeln gedrücktes Escape wartet auf weitere Eingabe.

## Beispiele

```text
qe /dd/startup
qe hallo.c
```

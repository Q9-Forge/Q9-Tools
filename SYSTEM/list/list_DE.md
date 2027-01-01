# list

Gibt den Inhalt einer oder mehrerer Textdateien auf die Standardausgabe aus.

## Aufruf

```
list [<opts>] {<path> [<opts>]}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-z` | Dateinamen zeilenweise von der Standardeingabe lesen. |
| `-z=<path>` | Dateinamen zeilenweise aus der Datei `<path>` lesen. |
| `-x` | Aus Kompatibilitätsgründen akzeptiert; Pfade werden unverändert geöffnet. |
| `-?` | Aufrufhilfe anzeigen und beenden. |

## Beschreibung

`list` öffnet jede angegebene Datei und schreibt ihren Inhalt auf die Standardausgabe. Mehrere Dateinamen können direkt auf der Kommandozeile übergeben oder über `-z` eingelesen werden. Die angegebenen Pfade werden unverändert geöffnet. Auf einem Terminal dürfen Zeilen mit CR, LF oder CR LF enden; in Dateien und Pipes gehen die Bytes unverändert.

## Beispiele

```
list /dd/startup
list file1.txt file2.txt
list -z=filelist.txt
```

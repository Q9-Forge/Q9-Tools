# more

Zeigt Dateien oder gepipte Eingaben seitenweise im Terminal an.

## Aufruf

```
more [-n Zeilen] [Datei ...]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-n N` | Bildschirmhöhe auf `N` Zeilen setzen (auch `-N`; Standard `23` oder `$LINES - 1`) |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Interaktiver Pager, der Dateien oder die Standardeingabe bildschirmweise mit
Cursor-Scrolling darstellt. Tasten werden direkt von `/term` gelesen, sodass
Pipelines sauber funktionieren. Steuerung: `Unten`/`Enter`/`j` (Zeile vor),
`Oben`/`k` (Zeile zurück), `Leertaste`/`f`/`BildAb` (Seite vor),
`b`/`BildAuf` (Seite zurück), `d`/`u` (halbe Seite vor/zurück), `g`/`G`
(Anfang/Ende) und `q` (beenden).

## Beispiele

```
more /dd/SYS/MAN/DE/ls.1
man ls | more
md /dd/SYS/MAN/DE/dir.1 | more
```

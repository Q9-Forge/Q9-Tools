# man

Zeigt Handbuchseiten an.

## Aufruf

```
man [-p] [-r] [-L Sprache] [-M Pfad] [-w] [Abschnitt] Name ...
man -k Stichwort ...
man -f Name ...
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-f` | Einzeilige Kurzbeschreibung je `Name` anzeigen (`whatis`) |
| `-k` | Kurzbeschreibungen nach `Stichwort` durchsuchen (`apropos`) |
| `-L Sprache` | Sprachverzeichnis direkt wählen (z. B. `DE`, `EN`) |
| `-M Pfad` | Verzeichnisse durch `:` getrennt (Standard: `MANPATH` oder `/dd/SYS/MAN`) |
| `-p` | Eingebauten Pager abschalten (direkt ausgeben) |
| `-r` | Rohtext ohne ANSI-Markdown-Formatierung ausgeben |
| `-w` | Pfad zur Handbuchseite ausgeben statt sie anzuzeigen |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Sucht in jedem Handbuchverzeichnis nacheinander unter `<dir>/<LANGUAGE>/`,
`<dir>/<LANGDEFAULT>/` (Standard `EN`) und direkt unter `<dir>/` nach
`Name.Abschnitt` (`.1`–`.9`), `Name` oder `Name.txt`. Seiten werden mit
ANSI-Markdown formatiert und auf einem Terminal automatisch seitenweise im
eingebauten Pager angezeigt (wie `more`; mit `-p`, `PAGER=cat` oder `-r` abschaltbar),
sofern nicht in eine Pipe umgeleitet wird. Fehlt eine Seite, wird ersatzweise
`<Name> -?` aufgerufen.

## Beispiele

```
man ls
man -L DE cat
man -k Verzeichnis
man dir | more
```

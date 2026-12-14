# banner

Gibt Zeichenketten in großen Buchstaben aus.

## Aufruf

```
banner [-c Zeichen] [-w Breite] Zeichenkette ...
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-c Zeichen` | Buchstaben mit diesem Zeichen zeichnen (Standard `#`) |
| `-w Breite` | Ausgabebreite in Spalten (Standard `80`); längere Texte brechen um |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Gibt jedes Argument als eigenes großes Banner in einer eingebauten 5x7-Schrift
(7 Zeilen hoch) aus. Zeichenketten, die breiter als die angegebene Spaltenzahl
sind, werden auf weitere Bannerzeilen umgebrochen. Ohne Textargument endet
`banner` mit Exit-Status 2.

## Beispiele

```
banner HALLO
banner -c '*' -w 60 "Q9 OS"
```

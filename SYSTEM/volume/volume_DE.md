# volume

Gemeinsame Gesamtlautstärke aller `/snd`-Audioströme abfragen oder einstellen.

## Aufruf

```text
volume [0-100]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `(keine)` | Dieser Befehl kennt keine Optionen; ein Ganzzahlwert von `0` bis `100` setzt die Gesamtlautstärke. |

## Beschreibung

`volume` öffnet `/snd` und liest oder ändert den Master-Ausgabepegel (`Q9A_SS_SND_MASTER`). Ohne Argument gibt der Befehl die aktuelle Gesamtlautstärke in Prozent aus. Mit einem Wert zwischen `0` und `100` setzt er die Lautstärke und zeigt den eingestellten Pegel an.

## Beispiele

```text
volume
volume 75
volume 0
```

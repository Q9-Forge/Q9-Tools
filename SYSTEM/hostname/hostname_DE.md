# hostname

Zeigt den Netzwerk-Hostnamen des Systems an oder setzt ihn.

## Aufruf

```text
hostname [<name>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

Ohne Argumente fragt `hostname` den Hostnamen des Systems (`gethostname`) ab und gibt ihn auf der Standardausgabe aus. Mit einem einzelnen Argument `<name>` wird der System-Hostname gesetzt (`sethostname`). Mehr als ein Argument führt zu einer Fehlermeldung.

Auf den 64-Bit-Systemen steht der Name in der Datei `/dd/ETC/hostname`; ohne sie lautet er `q9`.

## Beispiele

```text
hostname
hostname q9node1
```

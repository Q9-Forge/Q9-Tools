# alias

Listet systemweite Q9-Pfad-Aliase auf, legt sie an, ersetzt oder entfernt sie.

## Aufruf

```text
alias
alias <name> <absolute-path>
alias -d <name>
alias -?
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-d <name>` | Den angegebenen Alias entfernen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

Ohne Argumente listet `alias` alle aktiven systemweiten Pfad-Aliase auf. Eine privilegierte Shell kann mit `<name>` und `<absolute-path>` einen Alias anlegen oder ersetzen bzw. mit `-d <name>` einen Alias entfernen.

Aliasnamen unterscheiden nicht zwischen Groß- und Kleinschreibung und passen auf die erste Komponente eines absoluten Pfades. Ein Zielpfad darf selbst mit einem anderen Alias beginnen; IOMan weist Zyklen und Ketten mit mehr als acht Ersetzungen mit Fehler 215 zurück. Fehlgeschlagene Änderungen lassen bestehende Zuordnungen unberührt. Definitionen liegen im Speicher und werden beim Neustart zurückgesetzt.

## Beispiele

```text
alias
alias /play /dd/GAMES
dir /play
alias -d play
```

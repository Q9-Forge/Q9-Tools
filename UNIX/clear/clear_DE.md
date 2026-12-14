# clear

Löscht den Terminalbildschirm.

## Aufruf

```
clear [-?]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-?` | Hilfe anzeigen und beenden |

## Beschreibung

Sendet ANSI-Escape-Sequenzen (`\033[H\033[2J\033[3J`), setzt den Cursor in
die obere linke Ecke und löscht sowohl den sichtbaren Terminalbildschirm als
auch den Scrollback-Puffer.

## Beispiele

```
clear
```

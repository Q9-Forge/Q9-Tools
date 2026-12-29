# update

Startet den Update-Empfänger (Pi 400).

## Aufruf

```text
update
```

## Optionen

| Option | Beschreibung |
|--------|--------------|
| `-?` | Zeigt die Aufrufsyntax. |

Jedes andere Argument wird mit einem Parameterfehler abgelehnt.

## Beschreibung

`update` übergibt den Pi 400 an den USB-Update-Empfänger. Der Mac sendet dann mit den Q9-Update- und Installationswerkzeugen (`update_tool.py`, `install.py`) ein neues System oder Dateien. Der normale Betrieb endet, bis die Übertragung abgeschlossen ist und das System neu startet.

## Siehe auch

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`

# reboot

Startet das System neu.

## Aufruf

```text
reboot
```

## Optionen

| Option | Beschreibung |
|--------|--------------|
| `-?` | Zeigt die Aufrufsyntax. |

Jedes andere Argument wird mit einem Parameterfehler abgelehnt.

## Beschreibung

`reboot` startet den Rechner wie ein Reset neu. Nicht gespeicherte Daten laufender Programme gehen verloren. Der Kernel prüft, ob der Aufrufer das darf.

## Siehe auch

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`

# sdinfo

Zeigt den Zustand des SD-Controllers (Pi 400).

## Aufruf

```text
sdinfo
```

## Optionen

| Option | Beschreibung |
|--------|--------------|
| `-?` | Zeigt die Aufrufsyntax. |

Jedes andere Argument wird mit einem Parameterfehler abgelehnt.

## Beschreibung

`sdinfo` öffnet das Laufwerk `/dd` und gibt den Diagnosebericht des SD-Kartentreibers aus (Einrichtung des Controllers, Takt und Statuswerte hexadezimal). Nur der Systembenutzer (Gruppe 0) darf ihn aufrufen.

## Siehe auch

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`

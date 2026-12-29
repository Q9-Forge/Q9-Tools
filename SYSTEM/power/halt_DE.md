# halt

Hält das System an.

## Aufruf

```text
halt
```

## Optionen

| Option | Beschreibung |
|--------|--------------|
| `-?` | Zeigt die Aufrufsyntax. |

Jedes andere Argument wird mit einem Parameterfehler abgelehnt.

## Beschreibung

`halt` beendet alle Prozesse und hält den Prozessor an. Der Kernel prüft, ob der Aufrufer das darf. Danach den Rechner ausschalten oder zurücksetzen.

## Siehe auch

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`

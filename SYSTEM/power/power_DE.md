# power

Führt eine plattformspezifische Energie- oder Hardwarestatus-Operation über den Kernel aus.

## Aufruf

```
halt
reboot
update
usbstat
sdinfo
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Dieser Befehl akzeptiert keine Optionen oder Argumente; jeder Parameter führt zu einem Parameterfehler. |

## Beschreibung

`power` ist das gemeinsame Dienstprogramm hinter den plattformspezifischen Energie- und Steuerbefehlen (`halt`, `reboot`, `update`, `usbstat`, `sdinfo`). Auf dem Pi 400 öffnet `sdinfo` das eingehängte Volume `/dd`, ruft den Bericht über GetStat ab und schreibt ihn auf die Standardausgabe. Dafür sind Systemrechte erforderlich. Die übrigen Befehle verwenden `q9_power`.

## Beispiele

```
halt
reboot
sdinfo
```

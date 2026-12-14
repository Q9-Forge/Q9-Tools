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

`power` ist das gemeinsame Dienstprogramm hinter den plattformspezifischen Energie- und Steuerbefehlen (`halt`, `reboot`, `update`, `usbstat`, `sdinfo`). Jeder Befehl ruft die jeweilige Kernel-Operation (`q9_power`) auf; der Kernel prüft dabei die Berechtigung des aufrufenden Prozesses, bevor die Plattformaktion ausgeführt wird.

## Beispiele

```
halt
reboot
sdinfo
```

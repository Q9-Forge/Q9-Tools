# setime

Systemdatum und Systemzeit anzeigen oder setzen.

## Aufruf

```text
setime [<opt>] [yy mm dd hh mm ss]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-d` | Ausgabe der Zeit nach dem Setzen unterdrücken. |
| `-s` | Aus Kompatibilitätsgründen akzeptiert (Option für batteriegepufferte RTC; ohne Auswirkung). |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

Ohne Zeitargumente gibt `setime` das aktuelle Systemdatum und die Systemzeit im Format `yy/mm/dd hh:mm:ss` aus.

Werden sechs Zahlenfelder (`yy mm dd hh mm ss`) übergeben, setzt `setime` die Systemuhr über `_os_setime()` (zweistellige Jahreszahlen unter `70` werden als `20yy` interpretiert) und zeigt die neue Zeit an, sofern nicht `-d` angegeben ist.

## Beispiele

```text
setime
setime 26 12 14 10 30 00
setime -d 26 12 14 10 30 00
```

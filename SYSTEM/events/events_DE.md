# events

Zeigt die Event-Tabelle des Systems an oder löscht ein benanntes Event.

## Aufruf

```text
events [<opts>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-h` | Event-Werte hexadezimal ausgeben |
| `-k[=]<name>` | Das benannte Event löschen |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

Ohne `-k` liest `events` die Event-Tabelle des Q9-Systems Eintrag für Eintrag über `_os9_ev_info` aus und gibt `event ID` (Eventnummer im oberen 16-Bit-Wort, Tabellenindex im unteren, hexadezimal), `name`, `value`, `W-inc` (vorzeichenbehaftetes Warte-Inkrement), `S-inc` (vorzeichenbehaftetes Signal-Inkrement) und `links` (Benutzungszähler) aus.

Mit `-h` wird die Spalte `value` hexadezimal statt dezimal dargestellt. Mit `-k <name>` oder `-k=<name>` wird das angegebene Event über `_os_ev_delete` gelöscht.

## Beispiele

```text
events
events -h
events -k=my_event
events -k my_event
```

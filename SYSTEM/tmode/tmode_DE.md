# tmode

Optionen eines offenen SCF-Terminalpfads anzeigen oder ändern.

## Aufruf

```text
tmode [-w=<path>] [<option> ...]
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-w=<path>` | SCF-Pfadnummer auswählen (`0`–`31`; Standard ist `0`). |
| `-?` | Aufrufsyntax und Optionen anzeigen. |
| `upc` / `noupc` | Großbuchstaben-Umwandlung aktivieren oder deaktivieren. |
| `bsb` / `nobsb` | Löschen per Backspace-Leerzeichen-Backspace aktivieren oder deaktivieren. |
| `bsl` / `nobsl` | Zeilenlöschung per Backspace aktivieren oder deaktivieren. |
| `echo` / `noecho` | Eingabe-Echo aktivieren oder deaktivieren. |
| `lf` / `nolf` | Automatischen Zeilenvorschub nach Wagenrücklauf aktivieren oder deaktivieren. |
| `pause` / `nopause` | Seitenpause aktivieren oder deaktivieren (sofern vom Treiber unterstützt). |
| `null=<val>` | Anzahl der Füll-Nullen setzen (`0`–`255`). |
| `page=<val>` | Seitenlänge setzen (Alias `pag=<val>`). |
| `bell=<val>` | Klingelzeichen festlegen. |
| `bse=<val>` | Echo-Zeichen für Backspace festlegen. |
| `eof=<val>` | Dateiende-Zeichen festlegen (`0` deaktiviert es; aktualisiert auch `endofile`). |
| `intr=<val>` | Tastatur-Interrupt-Zeichen festlegen (`0` deaktiviert es). |
| `quit=<val>` | Tastatur-Quit-Zeichen festlegen (`0` deaktiviert es). |
| `insm` / `noinsm` | Einfügen oder Überschreiben |
| `moveleft=<val>` / `moveright=<val>` | Nach links oder rechts bewegen |
| `movebeg=<val>` / `moveend=<val>` | Zum Anfang oder Ende springen |
| `reprint=<val>` | Zeile bis zum Cursor erneut ausgeben |
| `truncate=<val>` | Rest der Zeile löschen |
| `delchrl=<val>` / `delchru=<val>` | Zeichen links vom oder unter dem Cursor löschen |
| `delwrdl=<val>` / `delwrdr=<val>` | Wort links oder rechts löschen |
| `deline=<val>` | Zeile löschen |
| `insrtmode=<val>` | Einfügemodus umschalten |
| `endofile=<val>` | Dateiende (1–31, 0 deaktiviert) |
| `endorec` | Satzende (schreibgeschützt) |

## Beschreibung

Ohne Einstellungsargumente zeigt `tmode` alle aktuellen Flags, Zeichen- und Zahlenwerte (einschließlich des schreibgeschützten Felds `eor`) sowie die aktiven Eingabebearbeitungs-Zuordnungen des gewählten SCF-Pfads (Standardpfad `0`) an.

Werte können dezimal, hexadezimal mit `0x`, in Caret-Steuerzeichen-Notation (`^C`, `^D`, `^H`, `^?`) oder als ASCII-Kürzel (`NUL`, `EOT`, `BEL`, `BS`, `HT`, `LF`, `CR`, `ESC`, `DEL`) angegeben werden. Änderungen wirken auf den offenen Pfad und alle duplizierten oder vererbten Referenzen darauf; ungültige oder nicht unterstützte Einstellungen lassen die bisherigen Optionen unverändert.

## Beispiele

```text
tmode
tmode noecho upc
tmode -w=1 nolf
tmode intr=3 quit=5
tmode eof=^D
tmode delchrl=^H deline=^U
```

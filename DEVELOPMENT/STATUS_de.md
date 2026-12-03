# Q9-Tools DEVELOPMENT – Status

English version: [STATUS.md](STATUS.md)

Übersicht: [../STATUS_de.md](../STATUS_de.md)

Stand: 2026-12-03. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (fe519a0) mit der Korrektur aus Q9-QCC PR #43, geprüft im Emulator Q9-Flux (68030).

## Legende

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt (Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug) |
| ✗ | für diese Architektur noch nicht verfügbar |

Für Q9/x86 ist noch kein Tool verfügbar: Im SDK fehlen die x86-Header und die x86-C-Bibliothek; bisher gibt es nur Probebauten der Objekte (docs/X86_PORTING_STATUS.md).

Die in den Bemerkungen genannten Ursachen 1 bis 6 stehen in [../STATUS_de.md](../STATUS_de.md#ursachen).

## Tools

| Tool | 68k | x86 | ARM64 | Ursache / Bemerkung |
|---|:-:|:-:|:-:|---|
| iso2kr | ⚪ | ⚪ | ⚪ | Host-Werkzeug, kein Q9-Profil |
| kr2iso | ⚪ | ⚪ | ⚪ | Host-Werkzeug, kein Q9-Profil |
| xiz | 🟢 | ✗ | ✗ | Entpacken auf Q9 byte-gleich zum Host (2026-12-02) |

## Fehlend gegenüber dem Referenzsystem

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (auf keiner Architektur verfügbar).

| Tool | 68k | x86 | ARM64 | Zweck |
|---|:-:|:-:|:-:|---|
| debug | ✗ | ✗ | ✗ | Debugger für Programme |
| editmod | ✗ | ✗ | ✗ | Moduleditor |
| make | ✗ | ✗ | ✗ | Bauwerkzeug auf dem Ziel (auf den Hosts: qmake) |
| mkdatmod | ✗ | ✗ | ✗ | Datenmodul aus einer Datei |
| moded | ✗ | ✗ | ✗ | Moduldeskriptor-Editor |
| padrom | ✗ | ✗ | ✗ | ROM-Abbild auffüllen |
| romsplit | ✗ | ✗ | ✗ | ROM-Abbild teilen |
| rpcdbgen | ✗ | ✗ | ✗ | – |
| rpcgen | ✗ | ✗ | ✗ | RPC-Codegenerator |

# Q9-Tools DEVELOPMENT – Status

English version: [STATUS.md](STATUS.md)

Übersicht: [../STATUS_de.md](../STATUS_de.md)

Stand: 2026-12-07. Automatisch geprüft per `tools/tests/run_tool_tests.sh --target all` (Host-Roundtrip-Tests für `iso2kr`, `kr2iso`, `xiz`; 68k in `Q9-Flux-68k`; ARM64 `-?` in `flux-q9-arm64 --readonly`).

## Legende

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt (Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug) |
| ✗ | für diese Architektur noch nicht verfügbar (geplant) |
| — | auf dieser Architektur systembedingt nicht möglich |

Für Q9/x86 ist noch kein Tool verfügbar: Im SDK fehlen die x86-Header und die x86-C-Bibliothek; bisher gibt es nur Probebauten der Objekte (docs/X86_PORTING_STATUS.md).

Die in den Bemerkungen genannten Ursachen 1 bis 6 stehen in [../STATUS_de.md](../STATUS_de.md#ursachen).

## Tools

| Tool | 68k | x86 | ARM64 | Ursache / Bemerkung |
|---|:-:|:-:|:-:|---|
| iso2kr | ⚪ | ⚪ | 🟡 | Host-Werkzeug (`--target host` PASS); ARM64 `-?` OK |
| kr2iso | ⚪ | ⚪ | 🟡 | Host-Werkzeug (`--target host` PASS); ARM64 `-?` OK |
| xiz | 🟢 | ✗ | ✗ | Entpacken auf Q9 byte-gleich zum Host (`--target host` + `xiz/tests/run_tests.sh` PASS) |

## Fehlend gegenüber dem Referenzsystem

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (noch auf keiner Architektur verfügbar; Ziel sind alle drei Architekturen). Die Spalte „Referenz“ sagt, in welcher Linie des Referenzsystems es den Befehl gibt: 68k, x86 oder beide.

| Tool | 68k | x86 | ARM64 | Referenz | Zweck |
|---|:-:|:-:|:-:|:-:|---|
| debug | ✗ | ✗ | ✗ | 68k | Debugger für Programme |
| editmod | ✗ | ✗ | ✗ | 68k + x86 | Moduleditor |
| make | ✗ | ✗ | ✗ | 68k + x86 | Bauwerkzeug auf dem Ziel (auf den Hosts: qmake) |
| mkdatmod | ✗ | ✗ | ✗ | 68k + x86 | Datenmodul aus einer Datei |
| moded | ✗ | ✗ | ✗ | 68k | Moduldeskriptor-Editor |
| padrom | ✗ | ✗ | ✗ | 68k + x86 | ROM-Abbild auffüllen |
| romsplit | ✗ | ✗ | ✗ | 68k + x86 | ROM-Abbild teilen |
| rpcdbgen | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| rpcgen | ✗ | ✗ | ✗ | 68k | RPC-Codegenerator |

# Q9-Tools – Status

English version: [STATUS.md](STATUS.md)

Stand: 2026-12-07. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main`, geprüft im Emulator Q9-Flux (68030). ARM64: geprüft in `flux-q9-arm64 --readonly` gegen `Q9SDK/DIST/ARM64/Pi400`. Host-Werkzeuge direkt auf dem Build-Host per `tools/tests/run_tool_tests.sh --target all` geprüft.

Stand je Gruppe; die einzelnen Tools mit einer Spalte je Architektur stehen in der STATUS-Datei des jeweiligen Gruppenverzeichnisses.

## Legende

| Zeichen | Bedeutung |
|---|---|
| 🟢 | baut, startet, ein typischer Aufruf liefert das erwartete Ergebnis |
| 🟡 | baut und startet, aber eingeschränkt (Funktion unvollständig, Ausgabe fehlerhaft oder nur der Start geprüft) |
| 🔴 | baut nicht, oder die Kernfunktion versagt |
| ⚪ | kein Q9-Ziel (reines Host-Werkzeug) |
| ✗ | für diese Architektur noch nicht verfügbar (geplant) |
| — | auf dieser Architektur systembedingt nicht möglich |

## Gruppen

| Gruppe | Tools | 68k 🟢 | 68k 🟡 | 68k 🔴 | ⚪ Host | x86 | ARM64 | fehlend ggü. Referenz | Details |
|---|--:|--:|--:|--:|--:|:-:|:-:|--:|---|
| SYSTEM | 49 | 45 | 4 | 0 | 0 | ✗ | 🟢 14 / 🟡 20 | 80 | [SYSTEM/STATUS_de.md](SYSTEM/STATUS_de.md) |
| UNIX | 17 | 17 | 0 | 0 | 0 | ✗ | ✗ | — | [UNIX/STATUS_de.md](UNIX/STATUS_de.md) |
| NETWORK | 29 | 9 | 5 | 15 | 0 | ✗ | ✗ | 56 | [NETWORK/STATUS_de.md](NETWORK/STATUS_de.md) |
| MEDIA | 4 | 0 | 4 | 0 | 0 | ✗ | ✗ | 2 | [MEDIA/STATUS_de.md](MEDIA/STATUS_de.md) |
| DEVELOPMENT | 3 | 1 | 0 | 0 | 2 | ✗ | 🟡 2 | 9 | [DEVELOPMENT/STATUS_de.md](DEVELOPMENT/STATUS_de.md) |
| **Summe** | **102** | **72** | **13** | **15** | **2** | ✗ | **🟢 14 / 🟡 22** | **147** |  |

Für Q9/x86 ist noch kein Tool verfügbar: Im SDK fehlen die x86-Header und die x86-C-Bibliothek; bisher gibt es nur Probebauten der Objekte (docs/X86_PORTING_STATUS.md).

ARM64 (SYSTEM & DEVELOPMENT): 36 Binaries in `Q9SDK/DIST/ARM64/Pi400/DD/CMDS` live über `flux-q9-arm64 --readonly` geprüft (14 funktional PASS + 22 Start-only `-?` OK, 0 FAIL).

Fehlende Befehle: Abgleich mit den Befehlssätzen beider Linien des Referenzsystems (68k und x86); die 14 Beispiel- und Testprogramme der Referenz sind nicht gezählt. Befehle, die es nur in Q9-Tools gibt, zählen nicht mit.

## Ursachen

1. `stdin`, `stdout` und `stderr` waren auf 68k nur Null-Platzhalter (`Q9-DEFS/include/stdio.h`): Text über `fputs`/`fprintf(stdout, …)` folgte keiner Umleitung und keiner Pipe, `fwrite`/`fread` auf diesen Streams übertrugen nichts. Behoben mit Q9-QCC PR #43; die Ampeln zeigen den Stand mit der Korrektur.
2. Netzwerk-Konfigurationsdatenbank (Phase D) zurückgestellt: Routen, Interfaces, inetd und host.conf fehlen in der Bibliothek; ob die Konfiguration künftig als Dateien unter `/etc` liegt, ist offen.
3. RPC-Client (Phase E) fehlt: `clnt_*` und `pmap_*` sind noch nicht in der Bibliothek.
4. Kernelstrukturen: `mdir`, `devs` und `procs` brauchen eine Kopie aus dem Kernelspeicher (`Q$CpyMem`) für Namen und vollständige Felder. Auf 68k seit 2026-12-06 mit einem kleinen Wrapper je Tool gelöst (wie in `qid`); die C-Bibliothek hat noch keine Bindung für `Q$CpyMem`. `procs` bringt zusätzlich eigene Wrapper für `IQ$SGetSt` (Gerätenamen der Pfade anderer Prozesse) und `Q$ID` mit.
5. Zeilenenden in Dateien: Die Bibliothek setzt `\n` nur am Terminal in CR um; schreibt ein Programm `\n` in eine Datei, bleibt dort LF stehen, während Q9-Textdateien ihre Zeilen mit CR beenden.
6. Der Linker meldet nur das erste fehlende Symbol; einem nicht gebauten Tool kann also mehr fehlen.

## Prüfverfahren

1. **Automatisierte Suite:** `sh tools/tests/run_tool_tests.sh --target all` (siehe [tools/tests/README_de.md](tools/tests/README_de.md)) baut und prüft die Host-Werkzeuge (`iso2kr`, `kr2iso`, `xiz`), spielt die 68k-Binaries in eine temporäre Image-Kopie für eine gebündelte `Q9-Flux-68k`-Session ein und prüft die ARM64-Werkzeuge in `flux-q9-arm64 --readonly`.
2. **Start:** Jedes gebaute Tool wird im Emulator einmal mit `-?` gestartet.
3. **Funktion:** Pro Tool ein typischer, ungefährlicher Aufruf (zum Beispiel `dir`, `grep`, `fixmod -u`, `save`, `cmp`, `ident`, `mdir`, `mfree`, `procs`, `host localhost`, `ping -c 1 127.0.0.1`). Ein Tool, das eine Gegenstelle (BOOTP, TFTP, Telnet), ein Gerät oder Schreibzugriff im nur-lesenden ARM64-Lauf braucht, ist auf Start geprüft (🟡).
4. **Host-Unit-Tests:** `python3 tools/tests/check_chown_owner.py` und `python3 tools/tests/check_qid_formats.py`.

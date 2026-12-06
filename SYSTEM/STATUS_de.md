# Q9-Tools SYSTEM – Status

English version: [STATUS.md](STATUS.md)

Übersicht: [../STATUS_de.md](../STATUS_de.md)

Stand: 2026-12-03. 68k: gebaut mit Profil `AQQ` gegen die C-Bibliothek aus Q9-QCC `main` (a682602) mit der Korrektur aus Q9-QCC PR #43, geprüft im Emulator Q9-Flux (68030).

Aktualisiert 2026-12-06 für devs, events, ident, mbr, mdir und procs sowie die vier MEDIA-Tools: gebaut gegen Q9-QCC `main` (a66bb22) und, als Prüfung von KNOWN_BUGS 15, gegen Q9-QCC PR #67 (6faadfd); geprüft im Emulator Q9-Flux (68030) gegen die Befehle des Referenzsystems im selben Boot.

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

ARM64 (🟡): wird im ARM64-Build von Q9-OS mit der Kleinlaufzeit aus ports/arm64 gebaut, hier nicht geprüft.

Die in den Bemerkungen genannten Ursachen 1 bis 6 stehen in [../STATUS_de.md](../STATUS_de.md#ursachen).

## Tools

| Tool | 68k | x86 | ARM64 | Ursache / Bemerkung |
|---|:-:|:-:|:-:|---|
| attr | 🟢 | ✗ | ✗ |  |
| binex | 🟢 | ✗ | ✗ | S-Records geprüft |
| break | 🟡 | ✗ | ✗ | nur Start geprüft (ruft den Systemdebugger) |
| build | 🟡 | ✗ | ✗ | legt die Datei an, aber mit LF statt CR als Zeilenende (Ursache 5) |
| chown | 🟢 | ✗ | ✗ |  |
| cmp | 🟢 | ✗ | ✗ |  |
| copy | 🟢 | ✗ | ✗ |  |
| count | 🟢 | ✗ | ✗ |  |
| date | 🟢 | ✗ | 🟡 |  |
| dcheck | 🟡 | ✗ | ✗ | nur lesend, keine Reparatur; arbeitet mit `/dd@`, mit `/dd` Fehler 214 |
| deiniz | 🟢 | ✗ | ✗ |  |
| del | 🟢 | ✗ | 🟡 | `-z` mit Namen von der Standardeingabe geprüft |
| deldir | 🟢 | ✗ | 🟡 | löscht ein leeres Verzeichnis, lehnt ein volles ab (behoben 2026-12-03: nach Entfernen des Verzeichnisattributs als Datei löschen) |
| devs | 🟢 | ✗ | ✗ | Geräte-, Treiber- und Dateimanagernamen, statischer Speicher und Benutzungszähler wie die Referenz (Q$CpyMem) |
| dir | 🟢 | ✗ | 🟡 | `dir`, `dir -e`; das letzte Zeilenende am Terminal braucht Q9-QCC PR #45 (putchar) |
| dump | 🟢 | ✗ | 🟡 |  |
| echo | 🟢 | ✗ | 🟡 | Umleitung und Pipe geprüft (braucht die Korrektur zu Ursache 1) |
| events | 🟢 | ✗ | ✗ | listet die Ereignistabelle wie die Referenz (braucht Q9-QCC PR #47, _os9_ev_info); W-/S-inc erweitert das Tool selbst mit Vorzeichen, richtig mit und ohne die Korrektur von KNOWN_BUGS 15 (Q9-QCC PR #67) |
| fixmod | 🟢 | ✗ | ✗ | `-u` geprüft |
| free | 🟢 | ✗ | ✗ | liest Sektor 0 und die Belegungstabelle des Rohgeräts; Ausgabe gleich zur Referenz |
| grep | 🟢 | ✗ | ✗ | in einer Datei ist das Zeilenende LF statt CR (Ursache 5) |
| help | 🟢 | ✗ | ✗ | gibt eine Hilfedatei aus (braucht die Korrektur zu Ursache 1) |
| hostname | 🔴 | ✗ | ✗ | baut nicht: `sethostname` fehlt (müsste ins Datenmodul `inetdb` schreiben, oder später nach `/etc`) |
| ident | 🟢 | ✗ | 🟡 | Formattexte ohne fremde Namen; ließ sich seit Edition 0.13 nicht mehr gegen die aktuelle qclib bauen (kein `UINT32_C`, `uint64_t`, `UINT32_MAX` in deren stdint.h), in ident.c behoben |
| iniz | 🟢 | ✗ | ✗ |  |
| link | 🟢 | ✗ | 🟡 |  |
| list | 🟢 | ✗ | ✗ | auch in eine Umleitung (braucht die Korrektur zu Ursache 1) |
| load | 🟢 | ✗ | 🟡 |  |
| makdir | 🟢 | ✗ | 🟡 |  |
| mbr | 🟢 | ✗ | ✗ | erkennt RBF auf `/dd@` (die Grenze von 1024 Sektoren pro Spur schloss Festplatten aus); Meldungen englisch |
| mdir | 🟢 | ✗ | 🟡 | `mdir`, `-e`, `-ea`, `-u`, `-t=`, Namen: Ausgabe wie die Referenz (Kopf und Name über Q$CpyMem) |
| mfree | 🟢 | ✗ | 🟡 |  |
| mv | 🟢 | ✗ | ✗ |  |
| paths | 🟢 | ✗ | ✗ |  |
| pd | 🟢 | ✗ | ✗ |  |
| pr | 🟢 | ✗ | ✗ |  |
| printenv | 🟢 | ✗ | ✗ |  |
| procs | 🟢 | ✗ | 🟡 | `procs`, `-a`, `-b`, `-e`, Prozessnummern, umgeleitete Pfade und Fehlerfälle wie die Referenz: MemSiz, Module & I/O, Last (2026-12-06) |
| qid | 🟢 | ✗ | ✗ |  |
| qsort | 🟢 | ✗ | ✗ |  |
| rename | 🟢 | ✗ | ✗ |  |
| save | 🟢 | ✗ | ✗ | gespeichertes Modul gleicht der Datei |
| setime | 🟢 | ✗ | ✗ |  |
| sleep | 🟢 | ✗ | 🟡 |  |
| tee | 🟢 | ✗ | ✗ | Datei und Standardausgabe geprüft (braucht die Korrektur zu Ursache 1) |
| touch | 🟢 | ✗ | ✗ |  |
| tr | 🟢 | ✗ | ✗ |  |
| unlink | 🟢 | ✗ | 🟡 |  |
| what | 🟢 | ✗ | ✗ |  |

## Fehlend gegenüber dem Referenzsystem

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (noch auf keiner Architektur verfügbar; Ziel sind alle drei Architekturen). Die Spalte „Referenz“ sagt, in welcher Linie des Referenzsystems es den Befehl gibt: 68k, x86 oder beide.

| Tool | 68k | x86 | ARM64 | Referenz | Zweck |
|---|:-:|:-:|:-:|:-:|---|
| activ | ✗ | ✗ | ✗ | x86 | angehaltenen Prozess fortsetzen |
| alias | ✗ | ✗ | ✗ | x86 | Pfadlisten-Aliase setzen |
| backup | ✗ | ✗ | ✗ | 68k + x86 | Datenträgersicherung |
| bfed | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| bootgen | ✗ | ✗ | ✗ | 68k + x86 | Bootstrap bzw. Bootdatei auf ein Gerät schreiben (68k: anderer Name) |
| cachechk | ✗ | ✗ | ✗ | x86 | Speicher- und Cache-Geschwindigkeit messen |
| cdeject | ✗ | ✗ | ✗ | x86 | CD auswerfen |
| cfp | ✗ | ✗ | ✗ | 68k + x86 | Befehlsdatei-Prozessor |
| cio | ✗ | — | — | 68k | C-E/A-Trapmodul (Modul, kein Befehl); nicht möglich auf x86, ARM64: 68k-Trapmodul |
| cmdd | ✗ | ✗ | ✗ | x86 | unklar |
| code | ✗ | ✗ | ✗ | 68k + x86 | Tastencodes anzeigen |
| com | ✗ | ✗ | ✗ | 68k | unklar |
| compress | ✗ | ✗ | ✗ | 68k + x86 | Textdateien verdichten |
| csl | ✗ | ✗ | ✗ | 68k + x86 | gemeinsames C-Bibliotheksmodul (Modul, kein Befehl) |
| cudo | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| delmdir | ✗ | ✗ | ✗ | x86 | Modulverzeichnis löschen |
| demoncd | ✗ | ✗ | ✗ | x86 | unklar |
| diskcache | ✗ | ✗ | ✗ | 68k + x86 | Plattencache steuern |
| dmppci | — | ✗ | ✗ | x86 | PCI-Konfiguration ausgeben; nicht möglich auf 68k: Q9/68k hat keinen PCI-Bus |
| dosfile | ✗ | ✗ | ✗ | x86 | DOS-Datei umwandeln |
| dpsplit | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| dsave | ✗ | ✗ | ✗ | 68k + x86 | Prozedurdatei zum Kopieren eines Verzeichnisbaums |
| edt | ✗ | ✗ | ✗ | 68k + x86 | Zeileneditor |
| exbin | ✗ | ✗ | ✗ | 68k + x86 | S-Records nach Binär |
| expand | ✗ | ✗ | ✗ | 68k + x86 | verdichteten Text entpacken |
| fcopy | ✗ | ✗ | ✗ | x86 | Dateien laut Skript auf eine Diskette kopieren |
| fdisk | ✗ | ✗ | ✗ | x86 | Partitionstabelle einer PC-Platte anzeigen und ändern |
| format | ✗ | ✗ | ✗ | 68k + x86 | Datenträger formatieren |
| frestore | ✗ | ✗ | ✗ | 68k + x86 | Dateisystem-Sicherung zurückspielen |
| fsave | ✗ | ✗ | ✗ | 68k + x86 | Dateisystem sichern |
| gimmeio | — | ✗ | — | x86 | unklar (der Name deutet auf x86-E/A-Ports); nicht möglich auf 68k, ARM64: x86-E/A-Ports |
| int10h | — | ✗ | — | x86 | PC-BIOS-Videointerrupt; nicht möglich auf 68k, ARM64: PC-BIOS |
| irqs | ✗ | ✗ | ✗ | 68k + x86 | Interrupt-Polling-Tabelle anzeigen |
| kermit | ✗ | ✗ | ✗ | 68k + x86 | serielle Dateiübertragung |
| lmm | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| ln | ✗ | ✗ | ✗ | x86 | Verweis auf eine Datei anlegen |
| loggerd | ✗ | ✗ | ✗ | x86 | unklar |
| login | ✗ | ✗ | ✗ | 68k + x86 | Benutzeranmeldung |
| loop | ✗ | ✗ | ✗ | x86 | Programme wiederholt ausführen |
| makmdir | ✗ | ✗ | ✗ | x86 | Modulverzeichnis anlegen |
| maps | ✗ | ✗ | ✗ | 68k | Speicherkarten der Prozesse |
| math | ✗ | — | — | 68k | Mathe-Trapmodul (Modul, kein Befehl); nicht möglich auf x86, ARM64: 68k-Trapmodul |
| mdattr | ✗ | ✗ | ✗ | x86 | Zugriffsrechte eines Modulverzeichnisses |
| merge | ✗ | ✗ | ✗ | 68k + x86 | Dateien nacheinander nach stdout |
| mount | ✗ | ✗ | ✗ | 68k + x86 | Dateisystem einhängen |
| mouse | ✗ | ✗ | ✗ | x86 | Mausdaten anzeigen |
| mshell | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| on | ✗ | ✗ | ✗ | 68k | unklar |
| p2init | ✗ | ✗ | ✗ | 68k + x86 | Erweiterungsmodule initialisieren |
| park | ✗ | ✗ | ✗ | x86 | Festplattenköpfe parken |
| partdgen | ✗ | ✗ | ✗ | 68k | Partitionsdeskriptoren |
| partition | ✗ | ✗ | ✗ | 68k | Platte partitionieren |
| pcformat | ✗ | ✗ | ✗ | 68k + x86 | PC-Datenträger formatieren |
| pciv | — | ✗ | ✗ | x86 | PCI-Geräte anzeigen; nicht möglich auf 68k: Q9/68k hat keinen PCI-Bus |
| pcmcia | — | ✗ | — | x86 | PCMCIA-Sockel (PC); nicht möglich auf 68k, ARM64: PC-Karten-Controller des PCs |
| pinfo | ✗ | ✗ | ✗ | x86 | Partitionsinformationen anzeigen |
| pwrstat | ✗ | ✗ | ✗ | 68k + x86 | Stromversorgungsstatus |
| rdtsc | — | ✗ | — | x86 | Zeittakt mit dem x86-Zeitstempelzähler messen; nicht möglich auf 68k, ARM64: x86-Befehl |
| rldd | ✗ | ✗ | ✗ | 68k | unklar |
| setpci | — | ✗ | ✗ | x86 | PCI-Register setzen; nicht möglich auf 68k: Q9/68k hat keinen PCI-Bus |
| shell | ✗ | ✗ | ✗ | 68k + x86 | Befehls-Shell |
| slm80386 | — | ✗ | — | x86 | CPU-spezifisches Modul für den 80386; nicht möglich auf 68k, ARM64: x86-CPU |
| slmmmx | — | ✗ | — | x86 | CPU-spezifisches Modul für MMX-Prozessoren; nicht möglich auf 68k, ARM64: x86-CPU |
| su | ✗ | ✗ | ✗ | 68k + x86 | Benutzer wechseln |
| suspend | ✗ | ✗ | ✗ | x86 | Prozess anhalten |
| symbios_info | ✗ | ✗ | ✗ | x86 | SCSI-Controller-Informationen |
| sysgo | ✗ | ✗ | ✗ | x86 | Startmodul (Modul, kein Befehl) |
| sysid | ✗ | ✗ | ✗ | x86 | Systemkennung anzeigen |
| tape | ✗ | ✗ | ✗ | 68k + x86 | Bandsteuerung |
| tapegen | ✗ | ✗ | ✗ | 68k + x86 | Boot-Band schreiben |
| tapestart | ✗ | ✗ | ✗ | 68k | Start vom Band |
| tar | ✗ | ✗ | ✗ | 68k + x86 | Bandarchiv |
| target | ✗ | ✗ | ✗ | 68k + x86 | unklar |
| tmode | ✗ | ✗ | ✗ | 68k + x86 | Terminal-Pfadoptionen (der ARM64-Build von Q9-OS erwartet SYSTEM/tmode) |
| tsmon | ✗ | ✗ | ✗ | 68k + x86 | Timesharing-Monitor (Anmeldung an Terminals) |
| umacs | ✗ | ✗ | ✗ | 68k + x86 | Bildschirmeditor |
| undel | ✗ | ✗ | ✗ | 68k + x86 | gelöschte Dateien zurückholen |
| unzip | ✗ | ✗ | ✗ | 68k | ZIP-Archive entpacken |
| vidbios | — | ✗ | — | x86 | Video-BIOS-Aufrufe (PC); nicht möglich auf 68k, ARM64: PC-BIOS |
| xmode | ✗ | ✗ | ✗ | 68k + x86 | Gerätedeskriptor-Optionen |

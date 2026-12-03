# Q9-Tools SYSTEM – Status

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
| deldir | 🔴 | ✗ | 🟡 | frisch angelegtes leeres Verzeichnis: „unable to remove directory“ – Fehler 214 |
| devs | 🟡 | ✗ | ✗ | keine Treiber- und Deskriptornamen (Ursache 4) |
| dir | 🟢 | ✗ | 🟡 | `dir`, `dir -e` |
| dump | 🟢 | ✗ | 🟡 |  |
| echo | 🟢 | ✗ | 🟡 | Umleitung und Pipe geprüft (braucht die Korrektur zu Ursache 1) |
| events | 🔴 | ✗ | ✗ | nicht umgesetzt: „requires the Q9 event-table query service“ |
| fixmod | 🟢 | ✗ | ✗ | `-u` geprüft |
| free | 🔴 | ✗ | ✗ | Fehler 208: Der Dateimanager kennt den Statuscode $43 (freier Platz) nicht |
| grep | 🟢 | ✗ | ✗ | in einer Datei ist das Zeilenende LF statt CR (Ursache 5) |
| help | 🟢 | ✗ | ✗ | gibt eine Hilfedatei aus (braucht die Korrektur zu Ursache 1) |
| hostname | 🔴 | ✗ | ✗ | baut nicht: `sethostname` fehlt (müsste ins Datenmodul `inetdb` schreiben, oder später nach `/etc`) |
| ident | 🟢 | ✗ | 🟡 | gibt im Formattext noch einen fremden Systemnamen aus (Namensregel) |
| iniz | 🟢 | ✗ | ✗ |  |
| link | 🟢 | ✗ | 🟡 |  |
| list | 🟢 | ✗ | ✗ | auch in eine Umleitung (braucht die Korrektur zu Ursache 1) |
| load | 🟢 | ✗ | 🟡 |  |
| makdir | 🟢 | ✗ | 🟡 |  |
| mbr | 🟡 | ✗ | ✗ | erkennt auf `/dd@` kein Format, obwohl RBF; Texte noch deutsch |
| mdir | 🟡 | ✗ | 🟡 | keine Modulnamen, Größen falsch (Ursache 4) |
| mfree | 🟢 | ✗ | 🟡 |  |
| mv | 🟢 | ✗ | ✗ |  |
| paths | 🟢 | ✗ | ✗ |  |
| pd | 🟢 | ✗ | ✗ |  |
| pr | 🟢 | ✗ | ✗ |  |
| printenv | 🟢 | ✗ | ✗ |  |
| procs | 🟡 | ✗ | 🟡 | Spalten verschoben (Priorität/Alter), keine Modulnamen (Ursache 4) |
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

Befehle des Referenzsystems, die es in Q9-Tools noch nicht gibt (auf keiner Architektur verfügbar).

| Tool | 68k | x86 | ARM64 | Zweck |
|---|:-:|:-:|:-:|---|
| backup | ✗ | ✗ | ✗ | Datenträgersicherung |
| bfed | ✗ | ✗ | ✗ | – |
| bootgen | ✗ | ✗ | ✗ | Bootdatei schreiben (Referenzname nicht übernommen) |
| cfp | ✗ | ✗ | ✗ | Befehlsdatei-Prozessor |
| cio | ✗ | ✗ | ✗ | C-E/A-Trapmodul (Modul, kein Befehl) |
| code | ✗ | ✗ | ✗ | Tastencodes anzeigen |
| com | ✗ | ✗ | ✗ | – |
| compress | ✗ | ✗ | ✗ | Textdateien verdichten |
| csl | ✗ | ✗ | ✗ | gemeinsames C-Bibliotheksmodul (Modul, kein Befehl) |
| cudo | ✗ | ✗ | ✗ | – |
| diskcache | ✗ | ✗ | ✗ | Plattencache steuern |
| dpsplit | ✗ | ✗ | ✗ | – |
| dsave | ✗ | ✗ | ✗ | Prozedurdatei zum Kopieren eines Verzeichnisbaums |
| edt | ✗ | ✗ | ✗ | Zeileneditor |
| exbin | ✗ | ✗ | ✗ | S-Records nach Binär |
| expand | ✗ | ✗ | ✗ | verdichteten Text entpacken |
| format | ✗ | ✗ | ✗ | Datenträger formatieren |
| frestore | ✗ | ✗ | ✗ | Dateisystem-Sicherung zurückspielen |
| fsave | ✗ | ✗ | ✗ | Dateisystem sichern |
| irqs | ✗ | ✗ | ✗ | Interrupt-Polling-Tabelle anzeigen |
| kermit | ✗ | ✗ | ✗ | serielle Dateiübertragung |
| lmm | ✗ | ✗ | ✗ | – |
| login | ✗ | ✗ | ✗ | Benutzeranmeldung |
| maps | ✗ | ✗ | ✗ | Speicherkarten der Prozesse |
| math | ✗ | ✗ | ✗ | Mathe-Trapmodul (Modul, kein Befehl) |
| merge | ✗ | ✗ | ✗ | Dateien nacheinander nach stdout |
| mount | ✗ | ✗ | ✗ | Dateisystem einhängen |
| mshell | ✗ | ✗ | ✗ | – |
| on | ✗ | ✗ | ✗ | – |
| p2init | ✗ | ✗ | ✗ | Erweiterungsmodule initialisieren |
| partdgen | ✗ | ✗ | ✗ | Partitionsdeskriptoren |
| partition | ✗ | ✗ | ✗ | Platte partitionieren |
| pcformat | ✗ | ✗ | ✗ | PC-Datenträger formatieren |
| pwrstat | ✗ | ✗ | ✗ | Stromversorgungsstatus |
| rldd | ✗ | ✗ | ✗ | – |
| shell | ✗ | ✗ | ✗ | Befehls-Shell |
| su | ✗ | ✗ | ✗ | Benutzer wechseln |
| tape | ✗ | ✗ | ✗ | Bandsteuerung |
| tapegen | ✗ | ✗ | ✗ | Boot-Band schreiben |
| tapestart | ✗ | ✗ | ✗ | Start vom Band |
| tar | ✗ | ✗ | ✗ | Bandarchiv |
| target | ✗ | ✗ | ✗ | – |
| tmode | ✗ | ✗ | ✗ | Terminal-Pfadoptionen (der ARM64-Build von Q9-OS erwartet SYSTEM/tmode) |
| tsmon | ✗ | ✗ | ✗ | Timesharing-Monitor (Anmeldung an Terminals) |
| umacs | ✗ | ✗ | ✗ | Bildschirmeditor |
| undel | ✗ | ✗ | ✗ | gelöschte Dateien zurückholen |
| unzip | ✗ | ✗ | ✗ | ZIP-Archive entpacken |
| xmode | ✗ | ✗ | ✗ | Gerätedeskriptor-Optionen |

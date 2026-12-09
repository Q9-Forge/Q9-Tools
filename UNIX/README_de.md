# Q9-Tools UNIX

English version: [README.md](README.md)

UNIX-Werkzeuge für Q9, die es unter gleichem Namen bei den Q9-Befehlen nicht gibt, jeweils
mit den üblichen UNIX-Optionen. Wie alle Q9-Werkzeuge antworten sie auf `-?` mit einer
Kurzbeschreibung und der Liste der Optionen. Das Modul trägt den UNIX-Namen (`ls`), die
Moduldatei das Präfix `Q` (`Qls`), wie in den anderen Gruppen.

| Werkzeug | Zweck |
|---|---|
| [banner](banner/README_de.md) | Gibt Zeichenketten in großen Buchstaben aus (7 Zeilen hoch, eigene 5×7-Schrift). |
| [calendar](calendar/README_de.md) | Erinnerungsdienst: gibt die Zeilen der Kalenderdatei für heute und morgen aus (freitags bis Montag). |
| [cat](cat/README_de.md) | Hängt Dateien aneinander und gibt sie aus (`-` oder keine Datei: Standardeingabe). |
| [chmod](chmod/README_de.md) | Ändert die Zugriffsrechte von Dateien, oktal oder symbolisch. |
| [df](df/README_de.md) | Zeigt Größe, Belegung und freien Platz der RBF-Datenträger. |
| [du](du/README_de.md) | Fasst die Belegung von Dateien und Verzeichnisbäumen zusammen. |
| [ls](ls/README_de.md) | Listet Verzeichnisinhalte auf: Spalten, eine Zeile je Eintrag oder Langformat. |
| [man](man/README_de.md) | Zeigt Handbuchseiten an; ohne Seite den Hilfetext des Befehls (`name -?`). |
| [ps](ps/README_de.md) | Momentaufnahme der laufenden Prozesse. |
| [rm](rm/README_de.md) | Entfernt Dateien oder Verzeichnisse. |
| [tree](tree/README_de.md) | Zeigt Verzeichnisinhalte als Baum (ASCII-Linien). |
| [uniq](uniq/README_de.md) | Filtert aufeinanderfolgende gleiche Zeilen. |
| [uptime](uptime/README_de.md) | Zeigt, wie lange das System läuft. |
| [version](version/README_de.md) | Gibt Systeminformationen aus (wie `uname`); ohne Option alles. |
| [wc](wc/README_de.md) | Zählt Zeilen, Wörter und Bytes (`-` oder keine Datei: Standardeingabe). |
| [whereis](whereis/README_de.md) | Findet Programm-, Quell- und Handbuchdateien von Befehlen. |
| [who](who/README_de.md) | Zeigt, wer angemeldet ist. |

## Gemeinsames Verhalten

- Optionen lassen sich zusammenfassen (`ls -la`); `--` beendet die Optionen, wo Dateien folgen.
- Rückgabewert 0 bei Erfolg, 1 bei einem Fehler, 2 bei falschem Aufruf.
- Fehlermeldungen nennen Werkzeug, Objekt und Q9-Fehlercode (`error #000:216`).
- Texteingaben mit CR- (Q9) oder LF-Zeilenenden werden angenommen; Ausgabezeilen enden mit CR.
- Abbildung auf Q9: Rechte Benutzer = Eigentümer, Andere = Öffentlich; auf 68k gelten die
  Eigentümerrechte für die ganze Gruppe (keine Gruppenbits). Q9 führt keinen Lastdurchschnitt
  und keine Anmeldeprotokolle: `uptime` zeigt die Zahl der Prozesse, `who` leitet die
  Sitzungen aus den Anmelde-Shells ab.

## Dateien

- `common/unix.h` – gemeinsame Hilfsfunktionen (Datum, Benutzernamen, Größen, Prozesszugriff)
- `common/unix_svc.a` – Systemaufruf-Wrapper für `ps`, `who`, `uptime`, `df`, `version`, `whereis`
- `manpages/*.1` – Handbuchseiten für `man`; sie gehören nach `/dd/SYS/MAN`

## Bauen und testen

```sh
qmake -P AQQ all                     # in UNIX/ oder im Wurzelverzeichnis von Q9-Tools
sh tools/tests/run_tool_tests.sh --target 68k --group UNIX
```

Stand: [STATUS_de.md](STATUS_de.md). Vorerst nur 68k; x86 und ARM64 werden noch nicht gebaut.

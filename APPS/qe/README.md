# qe – erste Fassung

Terminalbasierter Texteditor in C. Aufruf: `qe dateiname`. Eine fehlende
Datei wird erst beim Speichern angelegt. ANSI/VT100-Ausgabe wird vorausgesetzt.

Auf macOS: `qmake -P ACA all` (Apple Silicon) beziehungsweise `-P ACI`
(Intel); unter Linux `qmake -P LGL all`. Ergebnis: `build/qe`. Alternativ
`make CC=clang` oder `make CC=gcc` für `./qe`.

Q9/68k: `qmake -P AQQ all` baut mit der QCC-SDK-Konfiguration (`$Q9SDK`)
`build/qe-68k`. Das SDK muss eine qclib mit `_os_getstat` und `_os_setstat`
bereitstellen. Übersetzung, Linken und Betrieb wurden im 68k-Emulator
(Q9-Flux, CB030-Distribution) getestet; OS-9 steht noch aus. Windows ist
noch nicht angebunden.

Bildschirmgröße unter Q9/OS-9, beim Start in dieser Reihenfolge:

1. Fenstergröße vom Treiber (`SS_WSIZE`, Q9-Fenstermanager)
2. Abfrage beim Terminal per ANSI-DSR (`ESC[6n`), wie bei `q9sh`, `man` und `more`
3. Environment-Variablen `TERMROWS` und `TERMCOLS`
4. 80×24

Die ermittelte Größe wird in das Environment von `qe` zurückgeschrieben
(`TERMROWS`/`TERMCOLS`), damit später gestartete Kindprozesse sie erben. Das
Environment der aufrufenden Shell kann ein Programm nicht ändern; `q9sh`
aktualisiert seine Werte selbst per DSR.

Die obere Zeile zeigt die wichtigsten Befehle, die untere Dateiname, Änderung,
Zeile, Spalte und INS/OVR. Auf POSIX wird die Terminalgröße bei jeder Eingabe
ermittelt. Die Menüzeile ist zunächst eine Befehlsübersicht, kein aufklappbares
Menü. Die Steuerzeichen und Escape-Sequenzen sind noch nicht konfigurierbar.

- Pfeiltasten: bewegen; Home/End: Zeilenanfang/-ende; PageUp/PageDown (`Ctrl-U`/`Ctrl-D`): blättern
- Insert: Einfügen/Überschreiben (`INS`/`OVR`, gilt auch beim Einfügen aus dem Clipboard)
- Backspace und Delete: löschen; Enter: Zeile teilen; Tab: Tabulator einfügen
- `Ctrl-L`: Zeilennummern am linken Rand ein-/ausschalten (zeigt `<` bei horizontalem Scrollen)
- `Ctrl-E`: normale Auswahl starten / festsetzen / aufheben (`SEL*` / `SEL`); `Ctrl-A`: alles markieren
- `Ctrl-K`: Zeilen- und Spaltenblock-Auswahl starten / festsetzen / aufheben (`LIN*` / `BLK*` → `LINE` / `BLK`)
- `Ctrl-C` / `Ctrl-X` / `Ctrl-V`: Kopieren / Ausschneiden / Einfügen (Stream, ganze Zeilen und Rechteck-Blöcke)
- Maus (ANSI SGR): Linksklick setzt Cursor, Ziehen markiert, Mausrad scrollt
- `Ctrl-S`: speichern; `Ctrl-Q`: beenden, bei Änderungen zweimal zum Verwerfen

Einzelne Escape-Zeichen werden derzeit als Beginn einer Tastensequenz behandelt;
allein gedrücktes Escape wartet auf weitere Eingabe. Unicode-Darstellung und
Bearbeitung erfolgen noch byteweise; reine ASCII-Dateien sind vorgesehen.
Zeilenenden LF, CRLF und CR bleiben für bestehende Zeilen erhalten; neue Zeilen
verwenden den Stil der ersten vorhandenen Zeile. NUL-Bytes werden abgelehnt.

Speichern schreibt momentan direkt in die Zieldatei. Bei Schreibfehlern bleibt
der Puffer als geändert markiert, aber die Datei kann bereits unvollständig
sein. Für wichtige Dateien bitte bis zur Implementierung eines sicheren
Speicherverfahrens eine Sicherung verwenden. Bei abnormalem Programmabbruch
kann die Terminalkonfiguration unverändert im Rohmodus bleiben.

Der Puffer besteht aus einzeln wachsenden Zeilen. Änderungen innerhalb einer
Zeile zeichnen nur diese neu; Umbrüche und Scrollen aktualisieren den sichtbaren
Bereich. Syntaxfarben und andere aufwendige Hintergrundfunktionen sind nicht
enthalten.

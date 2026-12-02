# xiz

Listet, prüft und entpackt Hilfe-Bildarchive (`.xiz`). Ein solches Archiv liegt
neben den Hilfetexten (`.hlp`) eines Programms und enthält die Bilder, auf die
sie verweisen (`|BITMAP:name.bmp|`), meist mit einem Ordner je Sprache (`DE/`,
`EN/`). xiz läuft auf den Cross-Build-Rechnern (macOS, Linux, Windows) und auf
dem Q9-System (68k); geschrieben ist es in C11 ohne fremde Bibliotheken.

Englische Fassung: [README.md](README.md)

## Aufruf

```
xiz [<opts>] <archive.xiz>...
     -l        Einträge auflisten (Voreinstellung)
     -t        prüfen: jede Datei im Speicher entpacken, Größe und Prüfsumme vergleichen
     -x        alle Dateien entpacken, ein Unterverzeichnis je Archivordner
     -d=<dir>  unter <dir> statt im aktuellen Verzeichnis entpacken
     -o        vorhandene Dateien beim Entpacken ersetzen
     -?        Aufrufhilfe zeigen
```

Beispiel:

```
$ xiz -l editor.xiz
editor.xiz: version 1, 6 entries, 2001/12/04 21:29, "..."
    Size   Packed  Method   Date        Time   Attr      Name
       -        -  folder   -           -      00040000  DE/
   86710     5905  lzw      1998-10-14  17:47  00000606  DE/editor.bmp
...
$ xiz -x -d=bilder editor.xiz
```

Exit-Code: 0 alle Dateien in Ordnung, 1 eine Datei ließ sich nicht lesen,
entpacken oder schreiben oder hat eine falsche Prüfsumme, 2 falscher Aufruf.
Dateien mit falscher Prüfsumme werden trotzdem entpackt und gemeldet. Namen
mit Pfadtrennern, `.` oder `..` werden nicht entpackt. Die Meldungen des
Programms sind englisch.

## Archivformat

Alle Zahlen sind 32 Bit, Little Endian.

| Teil         | Inhalt |
|--------------|--------|
| Kopf         | 64 Byte: Version (1), Anzahl der Einträge, Kopfgröße (64), Größe des Verzeichnisses, 32 Byte Erzeugertext, 16 Byte Datumstext `JJJJ/MM/TT hh:mm` |
| Verzeichnis  | je Eintrag: Name mit abschließender 0, dann entpackte Größe, Attribute, Datum (`Jahr << 16 \| Monat << 8 \| Tag`), Uhrzeit (`Stunde << 8 \| Minute`), Art (1 Ordner, 0 Datei), gepackte Größe |
| Daten        | die gepackten Dateien hintereinander, in der Reihenfolge des Verzeichnisses |

Ein Ordnereintrag (Attributbit `0x40000`) hat keine Daten; die Dateien danach
gehören bis zum nächsten Ordnereintrag in diesen Ordner, Dateien vor dem ersten
Ordnereintrag in die Wurzel. Packverfahren, erkannt an den ersten Bytes:

- **lzw** – Format des Unix-Werkzeugs `compress` (`1F 9D`). Ältere Archive
  schreiben 0 in das Flag-Byte; solche Daten benutzen den Blockmodus, und xiz
  findet die größte Codebreite, indem es entpackt, bis die Größe zum
  Verzeichnis passt.
- **deflate** – gzip-Format (`1F 8B`) mit CRC-32 und Größe am Ende.
- **stored** – weder noch, gepackte gleich entpackte Größe.

## Bauen

| Profil | Plattform | Ergebnis |
|--------|-----------|----------|
| ACA, ACI | macOS arm64, x86_64 | `$(HOST_OUTPUT_DIR)/xiz` |
| LGL | Linux | `$(HOST_OUTPUT_DIR)/xiz` |
| WCW | Windows | `$(HOST_OUTPUT_DIR)/xiz.exe` |
| AQQ, LQQ, WQQ | Q9/68k, gebaut auf macOS, Linux, Windows | Modul `$(TARGET_OUTPUT_DIR)/xiz` |
| QQQ | Q9/68k, gebaut auf dem Q9 | Modul `$(TARGET_OUTPUT_DIR)/xiz` |

```sh
cd DEVELOPMENT/xiz
qmake -P ACA all      # macOS
qmake -P ACA test     # tests/run_tests.sh mit dem gebauten xiz
qmake -P AQQ all      # Q9/68k-Modul
```

Für Q9/68k nimmt qcc nur eine C-Datei. Der Bau übersetzt deshalb `xiz.c` mit
`-c`, assembliert `xiz_q9.a` (Anbindung von `Q$MakDir`, die die
Q9-C-Bibliothek nicht bietet) mit `qr68k` und bindet beides mit `q9_start.r`
und `qclib.l` (Stack 32 KB). Nötig ist ein qcc, das `-I` kennt (aktuelles
Q9-QCC).

Auf dem Q9-System hat die C-Bibliothek kein `errno`; Fehlermeldungen nennen dort
„file system error“ statt des genauen Grundes. Ausgepackte Dateien darf ihr
Eigentümer lesen und schreiben.

## Tests

`tests/run_tests.sh [<xiz>]` baut Archive aus erzeugten Daten (LZW mit 16 Bit
und Tabellenrücksetzungen, LZW mit Flag-Byte 0 und 13 Bit, Deflate mit festen,
dynamischen und ungepackten Blöcken, ungepackte Einträge, Ordner) und prüft
Auflisten, Prüfen, Entpacken, Überschreibschutz, eine falsche Prüfsumme, einen
unsicheren Namen, ein abgeschnittenes Archiv und einen falschen Aufruf. Es
braucht `cc`, `python3` und `compress`.

Bisher geprüft: ACA (alle Tests) und das AQQ-Modul im Q9-Emulator (Auflisten,
Prüfen und Entpacken von LZW- und Deflate-Archiven, Ordner über `Q$MakDir`,
Überschreibschutz; die ausgepackten Dateien sind identisch mit denen vom Wirt).
ACI, LGL, WCW, LQQ, WQQ und QQQ sind noch nicht getestet.

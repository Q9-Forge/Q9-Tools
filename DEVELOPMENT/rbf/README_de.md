# rbf

Englische Fassung: [README.md](README.md)

Kommandozeilenwerkzeug für rohe RBF-Dateisystemabbilder. Python 3 wird benötigt; weitere Pakete sind nicht erforderlich.

Die Beispiele werden aus dem Verzeichnis `Q9-Tools/DEVELOPMENT/rbf` ausgeführt. Eine Übersicht bietet `./rbf -?`; für einzelne Befehle funktioniert beispielsweise `./rbf create -?`.

```sh
# Leeres OS-9/68k-Image
./rbf create disk68.img --format os9-68k --size 10M --label DATEN

# OS-9000/x86-Image mit Inhalt aus einem Verzeichnis
./rbf create diskx86.img --format os9000-x86 --size 10M --tree ./dateien

# Datei an fester Stelle (z. B. Bootdatei, die der Lader am Stück liest)
./rbf create flash.img --format os9-68k --sector-size 512 --size 8064K --tree ./dd --place Q9Boot=128

./rbf list diskx86.img
./rbf extract diskx86.img ./ausgabe
./rbf check diskx86.img          # Konsistenz; --fix gibt verlorene Blöcke frei
python3 test_rbf.py
```

`--size` nimmt Bytes oder die binären Suffixe `K`, `M`, `G` entgegen. Das Image muss neu sein. `--sector-size` wählt beim Erzeugen 256, 512, 1024, 2048 oder 4096 Bytes; Standard sind 256 für OS-9/68k und 512 für OS-9000/x86. Die Blockgröße muss zum Treiber passen. Beim Lesen wird sie aus dem Identifikationssektor übernommen; bei alten 68k-Images ohne diese Angabe gilt 256. Mit `--sector-size` lässt sie sich beim Lesen überschreiben. `--offset` gibt den Anfang des Dateisystems innerhalb einer Containerdatei in Bytes an.

Das Werkzeug erzeugt klassische OS-9/68k-RBF-Dateisysteme und Little-Endian-OS-9000/x86-RBF-Dateisysteme. Das OS-9000-Layout folgt der Beschreibung im OS-9 Technical I/O Manual und der Initialisierung des Microware-RAM-Disk-Treibers. Bootsektoren, Partitionstabellen und bootfähige Systeme werden nicht erzeugt. Die Dateinamen beim Import müssen ASCII und höchstens 28 Zeichen (68k) bzw. 43 Zeichen (OS-9000) lang sein; symbolische Links und Sonderdateien werden abgewiesen. Inhalte werden binär kopiert; Besitz, Rechte und Zeitstempel werden nicht übertragen. Extraktion legt ein neues Zielverzeichnis an. RBF-Hardlinks und Verzeichniszyklen werden beim Lesen abgewiesen. OS-9000-Symlinks werden als gewöhnliche Dateien mit ihrem gespeicherten Inhalt ausgegeben.

Die Images wurden durch Rundlauf und unabhängige Leseprogramme geprüft. Ein Mount- und Schreibtest unter echtem OS-9000 steht noch aus. Vor produktivem Einsatz mit dem jeweiligen Treiber und der gewünschten Hardware testen.

`--place PFAD=LSN` (nur `os9-68k`, mehrfach möglich) legt die Daten einer Datei aus `--tree` zusammenhängend ab der angegebenen LSN ab; der Bereich wird vor dem übrigen Inhalt reserviert. Das braucht etwa der ESP32-Port, dessen Lader `Q9Boot` ab LSN 128 am Stück liest.

`--boot PFAD` (nur `os9-68k`) trägt eine Datei aus `--tree` als Bootdatei in LSN 0 ein, wie es `os9gen -e` tut: `DD_BT` (Offset `$15`, 3 Bytes) ist die LSN ihres Dateideskriptors, `DD_BSZ` (`$18`, 2 Bytes) ist 0. Ein Lader liest den Deskriptor und folgt seiner Segmentliste; die Datei darf also beliebig groß und zerstückelt sein. So lädt das CB030-Boot-ROM (Q9-Boot) seine Modulkette.

`check` durchläuft den Verzeichnisbaum und vergleicht die belegten Blöcke (Deskriptoren, OS-9000-Folgedeskriptoren, Segmente, Bitmap, Identifikationsblock) mit der Belegungsbitmap. Gemeldet werden doppelt belegte Blöcke oder solche außerhalb des Datenträgers, benutzte Blöcke, die in der Bitmap frei sind, Parität und Verkettung der Deskriptoren, `.`/`..`, Größen jenseits der belegten Blöcke und bei OS-9000 die Linkzähler (die Wurzel hat einen Link mehr, als Einträge auf sie zeigen, wie im RAM-Disk-Treiber). In der Bitmap belegte, aber unbenutzte Blöcke gelten als verloren; `--fix` gibt sie frei, aber nur, wenn sonst kein Fehler vorliegt. Rückgabewert 0 heißt konsistent. Klassische Datenträger werden pro Cluster und ohne Linkzähler geprüft.

Mit `qmake -P ACA` (bzw. `ACI`, `ICI`, `LGL`, `RGR`, `HGH`) wird `rbf` nach `DEVTOOLS/<Host>/BIN` installiert; die Abbild-Skripte in `Q9-OS/tools/image` finden es dort oder über `Q9_RBF`.

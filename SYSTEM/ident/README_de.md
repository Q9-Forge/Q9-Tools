# Qident

Q9-Befehl `ident` zur Anzeige von Modulköpfen. Der Modulname ist `ident`,
die erzeugte Ausgabedatei heißt `Qident`.

Liest den Q9-Modulkopf aus Dateien und zeigt Name, Größe, Edition,
Typ/Sprache, Zugriff, Ausführungsoffset, Datengröße und Stackgröße an.

## Formaterkennung

`ident` erkennt zusätzlich ELF, ROF-Objektdateien und das Syncwort `2D00D5BC`
der Bibliotheken. Für Bibliotheken wird derzeit nur das Format erkannt; Index,
Version, Bibliotheksname und Modulanzahl werden noch nicht dekodiert. Eine
Datei mit mehreren eingebetteten ROF-Syncwörtern wird als mögliche
zusammengefügte ROF-Bibliothek markiert. Das ist ausdrücklich ein Hinweis,
keine sichere Archivprüfung, weil ein Syncwort auch in Nutzdaten vorkommen
kann.

Kompakte 8-Bit-Module haben ein eigenes 9-Byte-Kopfformat mit Syncwort
`$87CD`; `ident` erkennt es und prüft dessen Kopf-Prüfbyte. Das Q9/68k- und
Q9/x86-Kopfformat verwendet `$4AFC` (auf Little-Endian-Systemen die Bytes
`FC 4A`) und hat eine längere Struktur. Diese Syncwörter unterscheiden die
Kopffamilien. Für ausführlichere ELF-/ROF- und Modulberichte mit
typabhängigen Kopferweiterungen gibt es `qid`.

Die Erkennung ist von der geplanten Bibliotheksunterstützung in `ql68`
getrennt.

## Q9/68k

Bau mit `qmake -P AQQ all` gegen die Q9-C-Bibliothek. Deren `stdint.h` kennt
`UINT32_C`, `uint64_t` und `UINT32_MAX` noch nicht; `ident.c` definiert vor dem
Einbinden des gemeinsamen Parsers einen Ersatz für `UINT32_C` und prüft die
Dateigröße ohne 64-Bit-Typen.

## Residente Module auf ARM64

Der ARM64-Bau übersetzt diese gemeinsame Quelle mit einem Lese-Adapter für
residente Module in `ident_arm64.h`. Er zeigt die gemeinsamen Modulfelder in
fester Reihenfolge: Name, Größe, Besitzer, CRC und Prüfergebnis, Kopfparität
und Prüfergebnis, Edition, Typ/Sprache und Attribute/Revision, Rechte, danach
bei ausführbaren Modulen die Offsets für Ausführung, Daten, Stack,
Initialisierung und Referenzen. Die Fußzeile deutet Typ, Sprache und
Attribute. Zahlenfelder zeigen normalerweise Hexadezimal- und Dezimalwert;
`-h` wählt nur hexadezimal.

```text
ident -m init
ident -m ident
ident -mq init kernel
ident -ms init
ident -mh q9sh
```

`-m` wählt residente Module, `-q` gibt eine Zeile pro Modul aus, und `-s`
zeigt eine Kurzausgabe nur für Module mit falscher CRC. Eine fehlerhafte
Parität oder CRC liefert einen Fehlerstatus. Optionen lassen sich
zusammenfassen oder hinter die Namen setzen. Unbekannte Optionen melden einen
Fehler. Ohne `-m` werden absolute Dateien über IOMan/RFM gelesen, z. B.
`ident /dd/module`. Die übrigen Profile außer ARM64 bleiben erhalten.

Die CRC-24 wird über jedes Modulbyte einschließlich der gespeicherten CRC neu
berechnet; die Kopfparität wird getrennt geprüft. Gelesen wird über den
begrenzten Modul-Schnappschussdienst des Kernels, ohne Links zu ändern und
ohne Kernelspeicher direkt einzublenden. Die Beschreibung des
AArch64-Objektcodes stammt aus dem aktuell geprüften Q9-Bootprofil; der
gemeinsame Kopf selbst enthält keine geprüfte ARM-Prozessorkennung. Der
Dateiparser ist gegen typische ARMv7-, PowerPC- und x86-Module geprüft. Eine
ARM-spezifische Ausgabe über die gemeinsame Befehlsreferenz hinaus wird nicht
behauptet.

## Moduldateien auf dem Wirt

Der nur lesende Parser in `include/q9_module_ident.h` wird von der
Dateiprüfung auf dem Wirt und vom residenten ARM64-Leser gemeinsam genutzt. Er
dekodiert Bytes ausdrücklich und prüft Grenzen, Modulnamen, Kopfparität und
CRC-24 unabhängig voneinander.

Unterstützte Profile sind Q9 6809 kompakt (9-Byte-Kopf), 68k (48 Byte
gemeinsamer Kopf), x86 Revision 1 (80 Byte) und Revision 2 (88 Byte), ARM
Revision 2 (88 Byte) und Big-Endian-PowerPC Revision 2 (88 Byte). Unbekannte
Revisionen werden abgelehnt, statt sie mit einem geratenen Aufbau zu deuten.
ARM wird als `ARM32/ARM64 unspecified` gemeldet; das Syncwort legt die
Containerfamilie fest, nicht die Befehlssatz-Verträglichkeit. Sprachen ohne
Objektcode lassen auf keine CPU schließen.

Aufruf auf dem Wirt (Xcode-Clang unter macOS):

```sh
xcrun clang -std=c11 -Wall -Wextra -Werror SYSTEM/ident/ident.c -o /tmp/q9-ident
/tmp/q9-ident /pfad/zum/modul
/tmp/q9-ident -q /pfad/zum/modul
python3 SYSTEM/ident/tests/module_formats_test.py [optionales-referenzmodul ...]
```

Auf dem Wirt wird das erste Modul einer Datei gemeldet; das Durchsuchen
zusammengefügter Module ist nicht eingebaut. Q9 unterstützt sowohl die
residente Prüfung mit `-m` als auch Dateien über IOMan/RFM. Die Prüfung lädt
oder startet nie fremden Code. Ein CRC- oder Paritätsfehler ergibt einen
Exit-Status ungleich 0.

Die Tests umfassen synthetische Profile, unabhängige Paritäts-/CRC-Fehler,
Abschneiden und ungültige Namensoffsets sowie ein veröffentlichtes
6809-CRC-Codewort.

Relative Dateinamen werden auf ARM64 jetzt gegen das aktuelle
Datenverzeichnis des Prozesses aufgelöst. Mit der Standard-RFM-Freigabe
funktioniert `ident init.mod` aus `/dd`. `chd` ändert dieses Verzeichnis,
während das residente `ident -m init` von Dateiverzeichnissen unabhängig ist.
Ausführung und Suche von der Platte sind eine eigene, noch offene Arbeit.

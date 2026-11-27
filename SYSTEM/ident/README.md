# Qident

Q9-Befehl `ident` zur Anzeige von Modulheadern. Der Modulname ist `ident`,
die erzeugte Ausgabedatei heißt `Qident`.

Liest den Q9-Modulheader aus Dateien und zeigt Name, Größe, Edition,
Typ/Sprache, Zugriff, Ausführungsoffset, Datengröße und Stackgröße an.

## Formaterkennung

`ident` erkennt zusätzlich ELF, ROF-Objektdateien und das libgen-Syncwort
`2D00D5BC`. Für libgen wird derzeit nur das Format identifiziert; Index,
Version, Bibliotheksname und Modulanzahl werden noch nicht dekodiert. Eine
Datei mit mehreren eingebetteten ROF-Syncwörtern wird als mögliche
zusammengefügte ROF-Bibliothek markiert. Das ist ausdrücklich ein Hinweis,
keine sichere Archivvalidierung, weil ein Syncwort auch in Nutzdaten
vorkommen kann.

Kompakte 8-Bit-Module haben ein eigenes 9-Byte-Kopfformat mit Syncwort
`$87CD`; `ident` erkennt und prüft dessen Header-Checkbyte. Das
Q9/68k- und Q9/x86-Kopfformat verwendet `$4AFC` (auf Little-Endian-Systemen
als Bytes `FC 4A`) und hat eine längere Struktur. Diese Syncwörter
unterscheiden die Headerfamilien. Für detailliertere ELF-/ROF- und
Modulberichte mit typabhängigen Header-Erweiterungen steht `qid` zur Verfügung.

Die Erkennung ist von der geplanten libgen-Unterstützung in `ql68` getrennt.

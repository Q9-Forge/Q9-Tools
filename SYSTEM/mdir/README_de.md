# Qmdir

Q9-Befehl `mdir`: zeigt das Verzeichnis der residenten Module.
Die erzeugte Datei heißt `Qmdir`, der Modulname im Kopf ist `mdir`.

## Optionen

- `mdir`: Modulnamen in Spalten, mit der Uhrzeit in der Titelzeile.
- `mdir -e`: Addr, Size, Owner, Perm, Type, Revs, Ed #, Lnk, Module name.
- `mdir -ea`: Sprache statt Typ.
- `mdir -u`: ein Name pro Zeile, ohne Titel.
- `mdir -t=<typ>` oder Modulnamen: Liste filtern (`-t=Driv`, `mdir kernel init`).
- `mdir -?`: Aufruftext.

Optionen lassen sich zusammenfassen (`-ea`) und dürfen vor oder hinter den
Modulnamen stehen; Typ und Modulnamen werden ohne Rücksicht auf Groß- und
Kleinschreibung verglichen.

## Q9/68k

Das Verzeichnis kopiert `Q$GModDr`. Die Kopffelder (Größe, Besitzer, Rechte,
Typ, Sprache, Attribute und Revision, Edition) und den Modulnamen holt
`Q$CpyMem` aus dem Systemspeicher (`mdir_cpymem.a`, derselbe Wrapper wie in
`qid`); die Linkzahl stammt aus dem Verzeichniseintrag. Die Ausgabe stimmt
Spalte für Spalte mit dem Referenzsystem überein.

Bau: `qmake -P AQQ all` in diesem Verzeichnis (`mdir.c` wird mit `-c`
übersetzt, `mdir_cpymem.a` mit `qr68k` assembliert, beides mit `ql68k`
gebunden).

## ARM64

Der ARM64-Bau liest den Modul-Schnappschuss des Kernels (`q9_module_entry`)
und zeigt dieselben Spalten; Adressen haben 16 Hexadezimalstellen. Kopfdaten
und Linkzahlen stammen aus dem Schnappschuss. Die Titelzeile lässt die
Uhrzeit weg, bis es einen Uhrzeit-Dienst gibt.

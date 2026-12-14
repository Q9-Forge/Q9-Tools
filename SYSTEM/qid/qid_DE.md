# qid

Q9-Module, relozierbare Objektdateien (ROF) und ELF-Binärdateien identifizieren und analysieren.

## Aufruf

```text
qid [<opts>] {<pattern> [<opts>]}
```

## Optionen

| Option | Bedeutung |
|--------|-----------|
| `-x` | Aktuelles Ausführungsverzeichnis statt des Datenverzeichnisses durchsuchen. |
| `-m` | Aktuell im Speicher residente Module (Modul-Directory) durchsuchen. |
| `-a` | Datenverzeichnis, Ausführungsverzeichnis und Speicher zusammen durchsuchen. |
| `-q` | Knappe einzeilige Ausgabe pro Fund erzeugen. |
| `-t` | Tabellarische Ausgabe mit einer Zeile pro Fund erzeugen. |
| `-?` | Aufrufsyntax und Optionen anzeigen. |

## Beschreibung

`qid` untersucht Dateien und residente Module, die auf `<pattern>` passen (unterstützt die Wildcards `*` und `?`, Standard ist `*`). Erkannt werden alle Q9-Modultypen mit ihren typspezifischen Header-Erweiterungen (Exec, Drvr, Desc, Systm und FMan), ROF-Objektdateien (`$DEADFACE`) sowie 32/64-Bit-ELF-Dateien (Little- und Big-Endian) einschließlich Section- und Program-Header-Tabellen.

Standardmäßig durchsucht `qid` das aktuelle Datenverzeichnis und gibt pro Fund einen ausführlichen Block aus. Mit `-x`, `-m` oder `-a` lassen sich weitere Fundorte wählen, mit `-q` oder `-t` kompaktere Ausgabeformate.

## Beispiele

```text
qid
qid -x shell
qid -m -t
qid -a -q "*.mod"
```

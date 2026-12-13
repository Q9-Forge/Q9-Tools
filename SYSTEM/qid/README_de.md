# qid

Erweitertes Q9-Werkzeug zur Identifikation und Analyse von Modulen,
ROF-Objektdateien und ELF-Binärdateien (`ident` bleibt als kompaktes
Standardwerkzeug daneben bestehen).

Erkennt und beschreibt:
- **alle** Q9-Modultypen mit ihrem jeweils passenden Header-Extension-Layout
  (inklusive Exec, Drvr, Desc, Systm und FMan gemäß `module.h`)
- **ROF** (Relocatable Object File, Sync `$DEADFACE`, Header + Modulname)
- **ELF** (32/64-Bit, Little- und Big-Endian) inkl. Section- und
  Program-Header-Tabelle

Modul- und ROF/ELF-Parsing sowie alle drei Fundorte (Platte, Ausführungs-
verzeichnis, Speicher) sind im Q9-Flux-Emulator getestet.

## Fundorte

| Option | Durchsucht |
|--------|-----------|
| (keine) | aktuelles Datenverzeichnis, Wildcard-fähig (`*`, `?`) |
| `-x` | aktuelles Ausführungsverzeichnis (über das `FAM_EXEC`-Zugriffsbit -- derselbe Mechanismus, den `F$Link`/`F$Load` für relative Pfadnamen benutzen) |
| `-m` | Module, die aktuell im Speicher resident sind (Modul-Directory) |
| `-a` | alle drei Fundorte zusammen |

**Wichtig:** Die Q9-Shell expandiert `*`/`?` selbst, bevor `qid` sie zu
sehen bekommt (der Pattern-Puffer ist deshalb auf 512 Einträge ausgelegt).
`qid`s eigener `wildmatch()` greift dort, wo ein Muster unexpandiert
durchgereicht wird.

## Technische Hinweise

1. **Verzeichniseinträge sind High-Bit-terminiert oder NUL-terminiert.**
   `_os_read()` auf einen mit `_os_open(".", FAM_READ|FAM_DIR[|FAM_EXEC])`
   geöffneten Pfad liefert rohe `struct dirent`-Records (`direct.h`),
   in denen der Name entweder mit gesetztem High-Bit im letzten Zeichen oder
   NUL-terminiert endet. `qid_read_mod_name()` unterstützt beide Varianten.
2. **`_os_read()` auf einem Verzeichnis liest ganze `DIRBLKSIZ`-Blöcke
   (256 Byte = 8 Records).**

## -m: Speicherzugriff über `F$CpyMem`

`qid` dereferenziert `md_mptr` aus dem Modulverzeichnis nicht direkt, sondern
kopiert jeden Header-Ausschnitt per `F$CpyMem` (`$1B`) über den Assembler-Wrapper
`qid_cpymem.a` mit `owner_pid=0` in einen eigenen Puffer.

## Stack-Größe

Für den Verzeichnis-Scan größerer Verzeichnisse wird im Build über `-olM=4k`
zusätzlicher Stack-Speicher reserviert (insgesamt 7168 Byte).

## Ausgabeformate

- (Standard) ein ausführlicher Block pro Fund, wie bei `ident`
- `-q` eine knappe Zeile pro Fund (wie `ident -q`)
- `-t` eine Tabelle, eine Zeile pro Fund

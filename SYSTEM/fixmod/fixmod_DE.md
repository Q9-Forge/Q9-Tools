# fixmod

Bearbeitet Q9-Modulheader und aktualisiert Header-Parität sowie Modul-CRC.

## Aufruf

```text
fixmod [<opts>] {<module>}
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-u` | Modul-CRC und Header-Parität neu berechnen |
| `-ur[=]<rev>` | Modul-Revisionsnummer setzen (hexadezimal) |
| `-ue[=]<edition>` | Modul-Editionsnummer setzen (hexadezimal) |
| `-up[=]<perm>` | Modul-Zugriffsrechte setzen (hexadezimal) |
| `-us[=]<size>` | Stackgröße in Bytes setzen (hexadezimal; nur Programm-/Subroutinen-Module) |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`fixmod` ändert Q9-Moduldateien direkt vor Ort und berechnet Header-Parität sowie die 24-Bit-Modul-CRC neu, sobald `-u` oder eine Änderungsoption angegeben ist. Es werden sowohl Big-Endian- (68k) als auch Little-Endian-Modulheader unterstützt.

Werte für `-ur`, `-ue`, `-up` und `-us` werden hexadezimal eingelesen und können mit `=`, direkt angehängt oder als nächstes Argument übergeben werden. Feldänderungen gelten jeweils für die nächste Moduldatei und werden danach zurückgesetzt, während `-u` für alle folgenden Module aktiv bleibt.

## Beispiele

```text
fixmod -u myprog
fixmod -ue=10 -ur=2 myprog
fixmod -up 0555 -us 4000 myprog
```

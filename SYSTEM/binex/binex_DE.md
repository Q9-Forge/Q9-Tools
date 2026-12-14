# binex

Wandelt eine Binärdatei in Motorola-S-Records um.

## Aufruf

```text
binex [<opts>] <inpath> [<outpath>]
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| `-a[=]<hex>` | Start-Ladeadresse hexadezimal (Standard: `0`) |
| `-s[=]<n>` | S-Record-Datentyp: `1` (`S1`/`S9`), `2` (`S2`/`S8`) oder `3` (`S3`/`S7`) (Standard: `1`) |
| `-r` | Vorhandene Ausgabedatei überschreiben |
| `-?` | Aufrufhilfe anzeigen |

## Beschreibung

`binex` kodiert `<inpath>` als Motorola-S-Records mit jeweils bis zu 16 Datenbytes pro Record und hängt den passenden Endrecord an (`S9` für `S1`, `S8` für `S2` bzw. `S7` für `S3`).

Wird `<outpath>` weggelassen oder als `stdout` angegeben, schreibt `binex` auf die Standardausgabe. Vorhandene Ausgabedateien werden nur mit `-r` überschrieben.

## Beispiele

```text
binex kernel.bin kernel.s19
binex -a=1000 -s=2 rom.bin rom.s28
binex -r -a 400000 boot.bin boot.s37
```

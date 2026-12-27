# tmode auf ARM32, ARM64, RISC-V, x86, x86-64 und ESP32

Inspiziert oder ändert die Optionen eines offenen SCF-Pfads. Standardpfad: 0.
Der Befehl wird aus diesem kanonischen Q9-Tools-Quellcode als kleingeschriebenes
Modul `tmode` paketiert. Das ältere 68k-Dienstprogramm unter Q9-OS/cmds bleibt
unverändert.

```text
tmode
tmode noecho upc
tmode noupc echo
tmode -w=1 nolf
tmode intr=0 quit=0
tmode intr=3 quit=5
tmode eof=ESC
tmode eof=^D
tmode delchrl=^H deline=^U
tmode insm moveleft=^B moveright=^F
tmode delchru=DEL
tmode delchrl=DEL
```

Flags: `upc`, `bsb`, `bsl`, `echo`, `lf`, `insm`, mit vorangestelltem `no` zum Deaktivieren.
Werte: `null`, `page` (Alias `pag`), `bell`, `bse`, `eof`, `intr`, `quit`.
Werte akzeptieren Dezimalzahlen, `0x`-Hexadezimalzahlen, Caret-Steuerzeichen
und gebräuchliche ASCII-Namen. `eor` wird angezeigt, ist jedoch schreibgeschützt.
Die Zuordnungsanzeige umfasst die implementierten Bearbeitungsfunktionen.
Die [Befehlsreferenz](tmode_DE.md) enthält alle Zuordnungen.
EOF-Änderungen aktualisieren sowohl die Eingabezuordnung als auch das EOF-Feld.
`eof=0` deaktiviert es.

Die C-Laufzeitumgebung verwendet auf allen genannten Zielplattformen denselben
560-Byte-Optionsdatensatz. Eine Änderung wirkt sich auf den offenen Pfad und
alle duplizierten oder vererbten Referenzen darauf aus. Unabhängige
Öffnungsvorgänge behalten ihre eigenen Optionen. Die End-of-Record-Taste ist
schreibgeschützt. Ungültige Einstellungen lassen die vorherigen Optionen
unberührt.

## Binäre Eingabe

Read umgeht die Bearbeitung. Deaktivieren Sie die Interrupt- und Quit-Behandlung
für eine binäre Übertragung, damit die Bytes 3 und 5 im Eingabestrom erhalten
bleiben. Stellen Sie die ursprünglichen Optionen sowohl bei Erfolg als auch im
Fehlerfall wieder her. Lassen Sie die Datensatzgröße und die Eingabezuordnung
unberührt.

```c
#include <modes.h>
#include <sg_codes.h>

error_code read_binary(path_id path, void *buffer, u_int32 *count)
{
    scf_path_opts saved, raw;
    error_code err = _os_gs_popt(path, &saved);
    if (err) return err;

    raw = saved;
    raw.pd_echo = raw.pd_alf = raw.pd_case = 0;
    raw.pd_pause = raw.pd_nulls = 0;
    raw.pd_intr = raw.pd_quit = 0;
    err = _os_ss_popt(path, &raw);
    if (err) return err;

    err = _os_read(path, buffer, count);
    error_code restore = _os_ss_popt(path, &saved);
    return err ? err : restore;
}
```

Speichern und setzen Sie die Optionen bei einer Mehrframe-Übertragung einmal vor
der Schleife und stellen Sie sie einmal danach wieder her. Verwenden Sie ReadLn
nur dann, wenn eine Datensatzbearbeitung gewünscht ist.

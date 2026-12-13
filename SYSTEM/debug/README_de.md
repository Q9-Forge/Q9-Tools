# Q9 ARM64-Benutzerprozess-Debugger

`debug program [arguments]` startet einen neuen Kindprozess, der vor seinem
ersten Befehl angehalten wird. Es ist eine Q9-System-Implementierung mit einer
nativen Befehlsschnittstelle und einer nativen ARM64-Service-ABI.

```text
debug version
r
l
t
g
```

| Befehl | Aktion |
| --- | --- |
| `r` | x0–x30, SP, PC und PSTATE anzeigen |
| `r x0 2a` | Allgemeines Register setzen; SP/PC-Änderungen werden geprüft |
| `d address [bytes]` | Lesbaren Zielspeicher ausgeben |
| `e address byte [...]` | Privaten Zielspeicher bearbeiten |
| `l [address [count]]` | Befehlswörter anzeigen und gängige ARM64-Befehle dekodieren |
| `b address` / `b` | Hardware-Befehlshaltepunkte setzen / auflisten |
| `c address` / `c` | Einen / alle Haltepunkte löschen |
| `t [count]` | Einzelschritt; blockierende Aufrufe halten an ihrem Rückkehr-PC |
| `g [address]` | Fortsetzen, optional mit vorherigem Setzen von PC |
| `p` | Laufendes oder wartendes Ziel anhalten |
| `w` | Auf Haltepunkt, Einzelschritt, Fehler oder Beendigung warten |
| `q` | Zielprozess beenden und Debugger verlassen |
| `?` | Hilfe |

Zahlen sind hexadezimal, optional mit `$` oder `0x`. Adressen können `pc`, `sp`,
`entry`, `code`, `data` oder ein `xN`-Register verwenden, jeweils mit `+`/`-`-Offsets.
Zum Beispiel zeigt `d pc 40` 64 Bytes an. `g` und `w` warten bis zu etwa einer
Sekunde; läuft das Ziel noch, kehrt die Eingabeaufforderung zurück, sodass `p` es
anhalten kann. Das Ziel teilt sich die Konsole; diese erste Version ist primär
für Programme gedacht, die nicht mit dem Debugger um Konsoleneingaben konkurrieren.

Je nach CPU-Unterstützung stehen bis zu vier Hardware-Befehlshaltepunkte zur
Verfügung. Sie werden für den EL0-Kontext des Ziels wiederhergestellt und für
andere Prozesse gelöscht. Anweisungen gemeinsamer Module werden niemals gepatcht.
Beim Fortsetzen ab einem Haltepunkt wird dieser eine Befehl übersprungen, bevor
der Haltepunkt wieder aktiviert wird. Fehlerstopps melden PC, ESR und FAR.
Unbekannte Befehle werden als `.word` angezeigt.

Die native `q9_debug`-API ist in `ports/common/include/debug.h` deklariert; die
versionierten Strukturen und Operationen befinden sich in Q9-OS `debug_abi.h`.
Anfragen sind auf den Kindprozess des Debuggers beschränkt. Nur dessen private
Daten-, Stack- und allokierte Blöcke können bearbeitet werden; lesbarer Speicher
umfasst zusätzlich das primäre Modulabbild. Kernel-Adressen, Schreibzugriffe auf
gemeinsam genutzten Text und privilegierte PSTATE-Änderungen werden abgewiesen.
Der Kernel beendet verbleibende Debug-Kindprozesse, wenn deren Debugger beendet
wird, auch bei abnormalem Beenden. Normale Beendigungen des Ziels werden gemeldet
und aufgeräumt (reaped).

Diese Version enthält keinen Kernel-/System-Debugger, kein Anhängen an eine
bestehende PID, keine Symbole, Watchpoints, Quellzeilen oder einen vollständigen
ARM64-Disassembler. Das aktuelle Backend nutzt architektonische ARM-Debug-Register
und fügt keinen boardspezifischen Kernel-Code hinzu. CPU-Debug-Funktionen müssen
für EL1 verfügbar sein. Die Validierung auf echter Pi-Hardware erfolgt getrennt
von der QEMU-Validierung.

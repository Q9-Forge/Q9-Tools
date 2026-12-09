# Qdevs

Zeigt die Gerätetabelle des Q9-Systems.
Die erzeugte Datei heißt `Qdevs`, der Modulname im Kopf ist `devs`.

```
devs        benutzte Einträge der Gerätetabelle zeigen
devs -?     Aufruftext
```

## Q9/68k

Größe, Anzahl und Adresse der Tabelle stammen aus den Systemglobalen
(`_getsys`); die Tabelle selbst und die Namen der Deskriptor-, Treiber- und
Dateimanager-Module holt `Q$CpyMem` aus dem Systemspeicher (`devs_cpymem.a`,
derselbe Wrapper wie in `qid`). Jeder benutzte Eintrag (Treiber gesetzt,
Benutzungszähler nicht 0) zeigt Gerät, Treiber, Dateimanager, statischen
Speicher des Treibers („Data Ptr“) und Benutzungszähler, in den Spalten des
Referenzsystems. Die Titelzeile nennt die Zahl der Einträge; den Systemnamen
aus der Titelzeile der Referenz zeigt `devs` nicht.

Bau: `qmake -P AQQ all` in diesem Verzeichnis.

## Q9/x86

Zeigt die Adresse der Geräteliste (`Q$GetDL`).

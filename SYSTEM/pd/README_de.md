# Qpd

Q9-Befehl `pd` zur Anzeige des aktuellen Arbeits- oder Ausführungsverzeichnisses.
Liest die Standardpfad-Gerätenamen über `_gs_devn()` und unterstützt `-a`,
`-x`, `-d` und `-?`.

## ARM64, RV64, x86 und ESP32

`pd` und `pd -d` zeigen das Datenverzeichnis an. `pd -x` zeigt das
Ausführungsverzeichnis an, und `pd -a` zeigt beide.

Führen Sie `paths` aus und übergeben Sie dann eine dezimale **System**-Pfadnummer
an `pd`. Beispielsweise meldet `pd 1` das Gerät, den Zugriffsmodus, den
Referenzzähler und jeden Prozess, der Systempfad 1 gemeinsam nutzt. Die lokalen
Pfadnummern neben jeder PID gehören zu diesem Prozess. SCF-Pfade zeigen außerdem
Bearbeitungs- und Echo-Optionen, Seitenlänge sowie Spalten- und Zeilentrenner an.
Pfadnummern können nach dem Schließen wiederverwendet werden. Führen Sie
`paths` erneut aus, wenn der Prozess beendet wurde.

Die Eigentümerliste deckt die lokalen Pfade 0 bis 31 ab. Auf x86 und ESP32
kennzeichnen `data` und `exec` Referenzen, die für Arbeitsverzeichnisse gehalten
werden. Ein Prozess kann eine Verzeichnisreferenz ohne nummerierten lokalen Pfad
halten.

# Qpaths

Q9-Befehl `paths` für die Pfad- und Geräteinspektion. Für jeden angegebenen
Pfad werden Pfad-ID, Gerät, aktuelle Position und Dateigröße über die
Q9-GetStat-Aufrufe ausgegeben.

## ARM64, RV64, x86 und ESP32

Führen Sie `paths` aus, um System-Pfadnummern, Gerätenamen, Lese-/Schreibzugriff
und Referenzzähler aufzulisten. Ein duplizierter oder vererbter lokaler Pfad
fügt eine Referenz auf denselben Systempfad hinzu. Verwenden Sie beispielsweise
`pd 3`, um Systempfad 3 zu inspizieren.

`paths /dd/startup` öffnet die Datei zur Inspektion und meldet die lokale
Pfadnummer des Befehls, das Gerät, den Anfangs-Offset und die Dateigröße.
Verwenden Sie `-h`, um numerische Werte hexadezimal auszugeben. Eine nicht
verfügbare Dateigröße wird als Null angezeigt.

Die Modusspalte verwendet `r` für Lesen, `w` für Schreiben und `x` für Ausführung.
Für ein Live-Beispiel auf einer Fensterkonsole führen Sie `sleep 30 >/w2 &` und
danach `paths` aus. Übergeben Sie die Nummer neben `/w2` an `pd`, solange der
Job läuft. Der Bericht sollte den lokalen Pfad 1 für `sleep` anzeigen. Sein Pfad
wird beim Beenden geschlossen.

# Qmfree

Q9-Befehl `mfree` zur Anzeige der Systemspeicherbelegung und freien Blöcke.
Die erzeugte Ausgabedatei heißt `Qmfree`, der Modulname im Header lautet `mfree`.

Die Zusammenfassung und die erweiterte Speicherübersicht nutzen den lokalen
Wrapper `q9_gblkmp.a` um `F$GBlkMp`. Der Wrapper kopiert Adress-/Größenpaare der
Fragmente und liefert die minimale Allokationsgröße, die Fragmentanzahl, den
gesamten RAM sowie den gesamten freien RAM zurück.

## ARM64-Q9-System-Anzeige

Der ARM64-Bericht verwendet native Speicherstatistiken des Q9-Systems:

- `mfree` gibt den aktuell freien RAM in K-Byte aus.
- `mfree -s` ergänzt die minimale Allokationsgröße, die Segmentanzahl und den
  Start-RAM.
- `mfree -e` zeigt diese Zusammenfassung sowie die Übersicht des freien
  Speichers mit Segmentadressen, exakten hexadezimalen Byte-Größen und
  K-Byte-Größen.

K-Byte bedeutet 1024 Byte, und Werte werden auf zwei Nachkommastellen gerundet.
Adressen werden auf ARM64 auf 16 Hexadezimalziffern mit führenden Nullen
aufgefüllt. Anzahlen und Größen stammen aus der Kernel-Arena (derzeit 1 MiB);
sie beschreiben nicht den gesamten RAM von QEMU. Die Segmentanzahl entspricht der
Anzahl der aktuell freien Fragmente. Es gibt keine erfundenen Farb- oder
Prioritätsspalten. Andere Zielprofile behalten ihre bestehenden Anzeigen bei.

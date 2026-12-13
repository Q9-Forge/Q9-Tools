# qlib

Verwaltet Bibliotheken, die aus aufeinanderfolgenden ROF-Membern bestehen:

```
qlib list library
qlib create output input...
qlib add library input output
qlib extract library member output
qlib remove library member output
qlib replace library member input output
```

Eingabeobjekte und -bibliotheken werden vor dem Kopieren jedes Members validiert.
Die Ausgabe muss ein neuer Pfad sein; vorhandene Dateien werden nicht absichtlich
überschrieben. Extract, Remove und Replace erfordern genau einen Member mit dem
angegebenen PSECT-Namen. Beim Ersetzen wird die übergebene ROF-Eingabe an der
Position des ausgewählten Members eingefügt. Die Reihenfolge der Member ist für den
68k-Linker wichtig. Indizierte LIB-GEN-Archive werden nicht unterstützt. Bei einem
Schreibfehler wird die unvollständige Ausgabe nach Möglichkeit entfernt.

Die Host-Prüfungen befinden sich in `DEVELOPMENT/rdump/test_rof.py`.

# rdump

`rdump file.r` liest ein ROF-Objekt oder aufeinanderfolgende ROF-Member und gibt
die Membernamen, Serie, Edition, den Typ und die Sektionsgrößen aus. Der gemeinsame
Reader unterstützt die Q9-68k-Serie 249, die QCC-x86-Serie 999 sowie die nativen
x86-Profile 9 und 9.2. Fehlerhafte oder nicht unterstützte Member führen zu einem
Fehler. Globale Symbole sowie externe und lokale Referenzdatensätze werden mit
ihrem Rohtyp und Wert bzw. Offset angezeigt. Indizierte LIB-GEN-Archive werden
noch nicht unterstützt.

`python3 DEVELOPMENT/rdump/test_rof.py` führt die hostseitigen Grenzprüfungen aus.

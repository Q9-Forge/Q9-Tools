# Qattr

Zeigt oder ändert die Dateiattribute im Q9-System. Der Modulname ist `attr`,
die erzeugte Moduldatei heißt `Qattr`.

Unterstützt werden die Anzeige und Änderung der Q9-Dateiattribute über
`stat()` und `chmod()`, außerdem `-?`, `-a`, `-q` und die Dateilistenoptionen
`-z`/`-z=<path>`. Die Attributbuchstaben sind `d`, `s`, `pe`, `pw`, `pr`,
`e`, `w` und `r`; mit `-n` werden folgende Attribute abgeschaltet.

`-x` wird als kompatible Option akzeptiert. Die Auflösung über das Execution
Directory wird ergänzt, sobald die gemeinsame Q9-Argument- und Pfadauflösung
bereitsteht.

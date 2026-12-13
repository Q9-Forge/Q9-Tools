# Qtouch

Q9-Befehl `touch` zur Pflege von Datei-Zeitstempeln. Die RBF-Dateideskriptor-
Schnittstelle wird direkt über `_os_gs_fd` und `_os_ss_fd` angesprochen.
Unterstützt werden `-c`, `-q`, `-x`, `-z` und `-?`.

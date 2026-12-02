# Development

Werkzeuge, die nicht nur für das Q9-System gedacht sind, sondern auch für die
Cross-Build-Systeme: Jedes Werkzeug hier baut für die Host-Profile (macOS,
Linux, Windows) und für Q9/68k, damit dasselbe Kommando auf dem
Entwicklungsrechner und auf dem Q9 zur Verfügung steht.

Englische Fassung: [README.md](README.md)

| Werkzeug | Zweck                                                     | Profile |
|----------|-----------------------------------------------------------|---------|
| `xiz`    | Hilfe-Bildarchive (`.xiz`) auflisten, prüfen, entpacken   | ACA, ACI, LGL, WCW; AQQ, LQQ, WQQ, QQQ |

Gebaut wird aus diesem Verzeichnis mit `qmake -P <profil> all`, z. B.
`qmake -P ACA all` für macOS oder `qmake -P AQQ all` für Q9/68k.
Host-Werkzeuge landen im `HOST_OUTPUT_DIR`, Q9-Module im `TARGET_OUTPUT_DIR`
des Profils.

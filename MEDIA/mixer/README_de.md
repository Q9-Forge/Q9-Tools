# mixer

Stellt den Klangregler (`/mix`, LMC1992-Art) ein und zeigt die Einstellungen.

Englische Fassung: [README.md](README.md)

## Aufruf

```
mixer                     Einstellungen anzeigen
mixer <wert>...           einstellen, danach anzeigen
mixer -?                  Aufruftext zeigen (Exit-Status 0, /mix nicht nötig)
```

| Wert           | Bedeutung                      | Bereich        |
|----------------|--------------------------------|----------------|
| `vol=<dB>`     | Gesamtlautstärke               | -80..0 dB      |
| `left=<dB>`    | links                          | -40..0 dB      |
| `right=<dB>`   | rechts                         | -40..0 dB      |
| `bass=<dB>`    | Bässe                          | -12..+12 dB    |
| `treble=<dB>`  | Höhen                          | -12..+12 dB    |
| `src=<liste>`  | Quellen in der Summe           | `ym`, `mp3`, `gus`, `all`, `none` |

Die Quellen werden mit `+` oder Komma verbunden, z. B. `src=ym+mp3`. Die Werte
gehen in 2-dB-Schritten; zu große oder zu kleine Werte begrenzt der Regler.
Die Anzeige lautet
`mixer: vol 0 dB, left 0 dB, right 0 dB, bass 0 dB, treble 0 dB, src ym+mp3+gus`.
Fehler gehen auf die Fehlerausgabe, z. B.
`mixer: can't open '/mix' - Error #000:221`; der Exit-Code ist die
Fehlernummer. Die Meldungen des Programms sind englisch.

## Voraussetzung

Treiber `lmc1992` und Deskriptor `mix` aus Q9-Port (`SCF/`) müssen geladen
sein.

## Tests

Boot-Tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_mixer_run.exp` und
`test_media_errors.exp`.

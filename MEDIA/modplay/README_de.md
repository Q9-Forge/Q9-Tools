# modplay

Spielt 4-Kanal-MOD-Dateien (Tracker-Module mit der Kennung `M.K.`, `M!K!`,
`FLT4` oder `4CHN` und 31 Samples) über den Sample-Chip GF1 (`/gus`). Die
Samples liegen im Klangchip; der 68k führt nur die Muster aus.

Englische Fassung: [README.md](README.md)

## Aufruf

```
modplay <file.mod>
modplay -?    Aufruftext zeigen (Exit-Status 0)
```

Abbruch mit ^C. Zu Beginn zeigt das Programm Titel und Umfang
(`modplay: <titel> - 2 patterns, 2 positions, 12 KB samples`), am Ende
`modplay: finished`. Die Samples dürfen zusammen höchstens 1 MB groß sein.
Fehler gehen auf die Fehlerausgabe, z. B.
`modplay: can't open '/dd/MUSIC/x.mod' - Error #000:216`; der Exit-Code ist
die Fehlernummer. Die Meldungen des Programms sind englisch.

## Voraussetzung

Treiber `gf1` und Deskriptor `gus` aus Q9-Port (`SCF/`) müssen geladen sein.

## Tests

Boot-Tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_modplay_run.exp` und
`test_media_errors.exp` (mit `Q9_AUDIO=0` ohne Ton).

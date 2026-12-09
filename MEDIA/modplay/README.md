# modplay

Plays 4-channel MOD files (tracker modules with the tag `M.K.`, `M!K!`, `FLT4`
or `4CHN` and 31 samples) through the GF1 sample chip (`/gus`). The samples
are loaded into the sound chip; the 68k only runs the patterns.

German version: [README_de.md](README_de.md)

## Usage

```
modplay <file.mod>
modplay -?    show the usage text (exit status 0)
```

^C stops playback. At the start the program shows the song title and size
(`modplay: <title> - 2 patterns, 2 positions, 12 KB samples`), at the end
`modplay: finished`. All samples together may use at most 1 MB. Errors go to
the standard error path, for example
`modplay: can't open '/dd/MUSIC/x.mod' - Error #000:216`; the exit status is
the error number.

## Requirements

The driver `gf1` and the descriptor `gus` from Q9-Port (`SCF/`) must be
loaded.

## Tests

Boot tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_modplay_run.exp` and
`test_media_errors.exp` (silent with `Q9_AUDIO=0`).

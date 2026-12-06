# opmplay

Plays VGM files (Video Game Music, the open register log format for sound
chips) through the YM2151 FM chip (`/snd`). The player executes the YM2151
register writes and the waits; commands for other chips are skipped.

German version: [README_de.md](README_de.md)

## Usage

```
opmplay <file.vgm>
opmplay -?    show the usage text (exit status 0)
```

^C stops playback. Unpack compressed `.vgz` files on the host first. The
program reports `opmplay: playing (^C stops)` and at the end
`opmplay: finished`. Errors go to the standard error path, for example
`opmplay: can't open '/dd/MUSIC/x.vgm' - Error #000:216`; the exit status is
the error number.

## Requirements

The driver `ym2151` and the descriptor `snd` from Q9-Port (`SCF/`) must be
loaded.

## Tests

Boot tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_opmplay_run.exp` and
`test_media_errors.exp` (silent with `Q9_AUDIO=0`).

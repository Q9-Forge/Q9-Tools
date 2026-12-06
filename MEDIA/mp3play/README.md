# mp3play

Plays MP3, WAV and FLAC files through the VS1053b audio decoder (`/mp3`).
FLAC works up to 192 kHz and 24 bits; above 48 kHz the decoder resamples.

German version: [README_de.md](README_de.md)

## Usage

```
mp3play <file.mp3|file.wav|file.flac>
mp3play -?    show the usage text (exit status 0)
```

^C stops playback. As soon as the sample rate is known, the program reports
the format (`mp3play: FLAC 48000 Hz Stereo`), at the end the playing time
(`mp3play: finished after 196 s`). Errors go to the standard error path, for
example `mp3play: can't open '/dd/MUSIC/x.mp3' - Error #000:216`; the exit
status is the error number.

## Requirements

The driver `vs1053` and the descriptor `mp3` from Q9-Port (`SCF/`) must be
loaded, for example `load /dd/CMDS/BOOTOBJS/vs1053` and
`load /dd/CMDS/BOOTOBJS/mp3`.

## Tests

Boot tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_mp3play_run.exp` and
`test_media_errors.exp` (silent with `Q9_AUDIO=0`).

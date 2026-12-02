# Q9 media tools

The group `MEDIA/` holds the programs for sound, image and video. The devices
themselves (drivers and descriptors) live in Q9-Port under `SCF/`, together
with the driver test `sndtest`; the emulator Q9-Flux emulates the chips.

German version: [MEDIA_TOOLS_de.md](MEDIA_TOOLS_de.md)

## Current state

| Tool      | Purpose                                    | Device | Driver    | Edition |
|-----------|--------------------------------------------|--------|-----------|---------|
| `mp3play` | play MP3, WAV and FLAC                     | `/mp3` | `vs1053`  | 5       |
| `modplay` | play 4-channel MOD files                   | `/gus` | `gf1`     | 3       |
| `opmplay` | play VGM files on the YM2151               | `/snd` | `ym2151`  | 4       |
| `mixer`   | volume, tone and source selection          | `/mix` | `lmc1992` | 3       |

Image: the host tool `xiz` lists, tests and unpacks help picture archives
(`.xiz`, pictures for `.hlp` help texts); see [`MEDIA/xiz/README.md`](../MEDIA/xiz/README.md).
Video: no tools yet.

The programs are 68k assembler and run on the Q9-System for 68k. They moved
here from Q9-Port on 2026-11-29. Since then they print their errors on the
standard error path (before, they only exited with the error number), and
their messages are English:

```
mp3play: can't open '/dd/MUSIC/x.mp3' - Error #000:216
mp3play: Error #000:244
```

The exit status is still the error number. The module files carry no `Q`
prefix because no other command uses these names; file name and module name
are the same.

## Sources

Every source starts with the Q9-Forge file header and has a header for each
function (see `CODING_RULES.md` in Q9-SDK). The names of the Q9-System
services, module attributes, access modes and the status codes of the sound
drivers are defined in `MEDIA/media_defs.d` (`Q9CALL`, `Q9_SVC_*`, `Q9_IO_*`,
`Q9_SS_*`, ...); the tools need no other include file and no library.

## Building

The sources are assembled with `qr68k` and linked with `ql68k`, both from the
QCC chain in the Q9-SDK (`$Q9SDK/macOS/ARM64/CMDS`).

```sh
cd MEDIA
qmake -P AQQ all
```

So far only the `AQQ` configuration (macOS arm64, target Q9/68k) is defined
and checked. Built from `MEDIA/`, the modules go to the `TARGET_OUTPUT_DIR`
of the SDK profile; built from the top, to `$(Q9SDK)/Q9/68K/CMDS_BY/AQQ`.
`-DTARGET_OUTPUT_DIR=<directory>` selects another directory. The full build
from the top currently fails in `SYSTEM/` and `NETWORK/` because `qcc` does
not accept `-I`; `MEDIA/` builds independently of that.

## Checks

- Every change that should not alter code (move, own definitions file,
  headers and comments) was checked bit for bit against the modules built
  before.
- Boot tests in Q9-Flux (`Q9-Flux-68k/test/expect/`): `test_mp3play_run.exp`,
  `test_modplay_run.exp`, `test_opmplay_run.exp`, `test_mixer_run.exp`, plus
  `test_media_errors.exp` for the error messages (device missing `#000:221`,
  file missing `#000:216`, long names). With `Q9_AUDIO=0` they run silently.

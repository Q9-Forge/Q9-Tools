# mixer

Sets the tone control (`/mix`, LMC1992 style) and shows its settings.

German version: [README_de.md](README_de.md)

## Usage

```
mixer                     show the settings
mixer <value>...          change, then show the settings
mixer -?                  show the usage text (exit status 0, /mix not needed)
```

| Value          | Meaning                        | Range          |
|----------------|--------------------------------|----------------|
| `vol=<dB>`     | master volume                  | -80..0 dB      |
| `left=<dB>`    | left channel                   | -40..0 dB      |
| `right=<dB>`   | right channel                  | -40..0 dB      |
| `bass=<dB>`    | bass                           | -12..+12 dB    |
| `treble=<dB>`  | treble                         | -12..+12 dB    |
| `src=<list>`   | sources in the mix             | `ym`, `mp3`, `gus`, `all`, `none` |

Sources are joined with `+` or a comma, for example `src=ym+mp3`. Values go in
steps of 2 dB; the tone control limits values that are too large or too
small. The display reads
`mixer: vol 0 dB, left 0 dB, right 0 dB, bass 0 dB, treble 0 dB, src ym+mp3+gus`.
Errors go to the standard error path, for example
`mixer: can't open '/mix' - Error #000:221`; the exit status is the error
number.

## Requirements

The driver `lmc1992` and the descriptor `mix` from Q9-Port (`SCF/`) must be
loaded.

## Tests

Boot tests in Q9-Flux: `Q9-Flux-68k/test/expect/test_mixer_run.exp` and
`test_media_errors.exp`.

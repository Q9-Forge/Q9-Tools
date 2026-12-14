# play

Play signed 16-bit PCM WAV files or a test melody via `/snd`.

## Usage

```
play [-o <output>] [<file>]
play -l
play -w <file>
```

## Options

| Option | Description |
| --- | --- |
| `-l` | List available audio outputs on `/snd` along with `connected` and `active` status. |
| `-o <output>` | Select the audio output route (`auto`, `hdmi`, `phones`, `speaker`, `lineout`), optionally followed by `<file>`. |
| `-w <file>` | Generate a 12-note sample melody as a mono 16-bit 24 kHz WAV file at `<file>`. |

## Description

`play` opens the `/snd` audio device and plays a signed 16-bit PCM WAV file (mono or stereo, 8000–48000 Hz). When invoked without a file name, it plays a short ascending 4-note test melody. Use `-l` to inspect available outputs, `-o` to route playback to a specific output, or `-w` to save a sample WAV file for testing.

## Examples

```
play
play -l
play -o phones music.wav
play -w sample.wav
```

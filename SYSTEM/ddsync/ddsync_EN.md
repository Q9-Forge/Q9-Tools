# ddsync

Target-side serial file synchronization receiver for Q9 systems.

## Usage

```text
ddsync
```

## Options

| Option | Description |
| --- | --- |
| *(none)* | Runs directly as the serial protocol receiver when started by the host sender |

## Description

`ddsync` is the Q9 target receiver for synchronizing system and command files over a trusted serial connection. It is launched automatically by the host-side `ddsync.py` sender from an idle Q9 shell.

Depending on the target profile, `ddsync` announces either `Q9SLOTS Q9SYNC1` (PC and Pi profiles with 4096-byte or hex-framed transfers) or `Q9FIXED Q9SYNC1` (ESP32 profile using 120-byte data frames). For each file header, it checks whether the destination already matches by size and CRC32, receives raw or LZ4-compressed data with per-frame CRC32 verification, reads back written files, and stages updates safely using `.new` and `.old` backup files.

By default the ESP32 sender updates only `CMDS/`. A receiver with two boot banks also announces `Q9BANKS`. Use `--boot` to write `Q9Boot` to the inactive bank, validate the modules and reboot. The previous bootfile remains available as `Q9Boot.old`.

## Examples

```text
python3 tools/image/ddsync.py pc tools/image/x86/build/optiplex/dist --port /dev/cu.usbserial-12 --reboot
python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --reboot
python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --boot
python3 tools/image/ddsync.py pi400 kernel/ports/arm64/build/sdboot
```

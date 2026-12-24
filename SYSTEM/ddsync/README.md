# ddsync

Run the sender from the Q9-OS repository with an idle Q9 shell on a trusted
serial connection. The sender starts the receiver.

```sh
python3 tools/image/ddsync.py pc tools/image/x86/build/optiplex/dist --port /dev/cu.usbserial-12 --reboot
python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --reboot
python3 tools/image/ddsync.py pi400 kernel/ports/arm64/build/sdboot
```

Use `--bootstrap` once on a Pi still running `usbinstall` v4. The host uses
that protocol only to install `CMDS/ddsync`. The Pi normally starts the SD
bootstrap through the RAM updater after a change. Use `--no-boot` to remain
in the shell. The PC recovery installer works independently before Q9 boots.

## Protocol

The PC and Pi receiver announces `Q9SLOTS Q9SYNC1`. Each frame ends with the little-endian
CRC32 of its payload. The receiver requests a 108-byte header with `H`.
The header contains three little-endian 32-bit fields for uncompressed size,
uncompressed CRC32 and transmitted size, followed by a 96-byte NUL-padded
relative ASCII path. A smaller transmitted size indicates one raw LZ4 block.

* `B` requests up to 4096 bytes of transmitted content. `R` requests the last
  frame again. The receiver checks both frame and file CRCs.
* `S` means the destination already matches. `W` means a closed file passed
  readback and publication. `E` stops the session.
* An all-zero header ends the file list. The receiver replies `K`.

The recovery profile uses raw frames and can reuse identical files from
`/r0`. It stages the bootfile and writes ordinary files directly under
`/h0`. The removable profile uses printable hex lines of up to 120 bytes
each, acknowledged with `A`. It stages each file under `/dd` and requests
`COMMIT` with `V` after readback. The host ends the session with `DONE` or
`BOOT`, waits for `K` and sends `GO` before RAM boot.

After publishing a verified command under `/dd/CMDS`, the removable receiver removes its temporary `.old` backup.

The PC and Pi profiles reserve `q9boot.new` for staging and `q9boot.old` for recovery.
A failed transfer can leave earlier files installed. Retry the transfer
before rebooting.

## ESP32 boot banks

The ESP32 uses the same raw SCF transport as the PC. Its `Q9FIXED Q9SYNC1`
handshake selects 120-byte data blocks so a frame fits the polled UART
FIFO. Each command is limited to 28 KiB. By default only the relocatable
commands in `CMDS/` are synchronized. On a dual-bank installation the
receiver advertises `Q9BANKS` before the usual handshake. Use
`python3 tools/image/ddsync.py esp32 --port /dev/cu.usbserial-0001 --boot`
to include the resident stream and reboot. The receiver streams it
uncompressed through its existing workspace and validates the inactive
bank through the port adapter before rotating the names. The two RBF
extents stay allocated across updates.

The receiver verifies `.new` before renaming the previous command to
`.old`. It removes that backup after publication. A pre-existing staging
or backup file stops replacement so a retry cannot destroy recovery data.

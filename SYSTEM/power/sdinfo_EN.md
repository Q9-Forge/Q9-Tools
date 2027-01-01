# sdinfo

Show the SD controller status (Pi 400).

## Usage

```text
sdinfo
```

## Options

| Option | Description |
|--------|-------------|
| `-?` | Display the command syntax. |

Any other argument is rejected with a parameter error.

## Description

`sdinfo` opens the volume `/dd` and prints the diagnostic report of the SD card driver (controller setup, clock and status values in hexadecimal). Only the system user (group 0) may call it.

## See also

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`

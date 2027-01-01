# update

Start the update receiver (Pi 400).

## Usage

```text
update
```

## Options

| Option | Description |
|--------|-------------|
| `-?` | Display the command syntax. |

Any other argument is rejected with a parameter error.

## Description

`update` hands the Pi 400 over to the USB update receiver. The Mac then sends a new system or files with the Q9 update and install tools (`update_tool.py`, `install.py`). Normal operation ends until the transfer is complete and the system restarts.

## See also

`halt`, `reboot`, `update`, `usbstat`, `sdinfo`

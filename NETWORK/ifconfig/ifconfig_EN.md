# ifconfig

Displays the settings of the network interface.

## Usage

```text
ifconfig [interface]
```

## Options

| Option | Description |
| --- | --- |
| `-?` | Displays the syntax. |

## Description

`ifconfig` displays the address and state of the interface, `enet0` by default. On the Pi 400 `enet0` is the WLAN. The command only displays settings; the router assigns the address by DHCP.

## Examples

```text
ifconfig
ifconfig enet0
```

## See also

`netstat`, `wifijoin`

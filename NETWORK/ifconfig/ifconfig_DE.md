# ifconfig

Zeigt die Einstellungen der Netzwerkschnittstelle.

## Aufruf

```text
ifconfig [interface]
```

## Optionen

| Option | Beschreibung |
| --- | --- |
| `-?` | Zeigt die Aufrufsyntax. |

## Beschreibung

`ifconfig` zeigt Adresse und Zustand der Schnittstelle, ohne Angabe die von `enet0`. Auf dem Pi 400 ist `enet0` das WLAN. Der Befehl zeigt nur an; die Adresse vergibt der Router per DHCP.

## Beispiele

```text
ifconfig
ifconfig enet0
```

## Siehe auch

`netstat`, `wifijoin`

# break

Ruft den Q9-Systemdebugger auf.

## Aufruf

```text
break
```

## Optionen

| Option | Bedeutung |
| --- | --- |
| *(keine)* | Jedes Argument gibt die Aufrufhilfe aus und beendet mit Status `1` |

## Beschreibung

`break` ruft den Q9-Systemdebugger über den Systemaufruf `_os_sysdbg` auf. Das Verhalten hängt davon ab, ob im laufenden Kernel ein Systemdebugger installiert und aktiviert ist. Ist kein Debugger verfügbar, gibt `break` eine Fehlermeldung aus und beendet mit Status `1`.

## Beispiele

```text
break
```

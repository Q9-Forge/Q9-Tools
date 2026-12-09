# Q9-Tools Test-Suite (`tools/tests/`)

Englische Version: [README.md](README.md)

Automatisierte Start- (`-?`) und Funktionstests für Q9-Tools auf den Zielen `host`, `68k` und `arm64` sowie gezielte Host-Unit-Tests.

## Skripte

| Datei | Zweck |
|---|---|
| `run_tool_tests.sh` | Shell-Einstieg; lädt optional `${Q9_ENV_FILE:-$HOME/.config/q9/target_env.sh}` und startet `test_all_tools.py` |
| `test_all_tools.py` | Konfigurierbare Python-3-Test-Suite (`host`, `68k`, `arm64`, `all`) mit optionalem JSON-Bericht |
| `check_chown_owner.py` | Host-Unit-Test für `SYSTEM/chown` (Owner-Breiten & Überlaufprüfung für 68k & x86) |
| `check_qid_formats.py` | Host-Unit-Test für `SYSTEM/qid`-Ausgabeformate |

## Konfiguration

Es gibt keine hartkodierten Benutzerpfade. Alle Pfade werden über CLI-Optionen oder Umgebungsvariablen (bzw. `$HOME/.config/q9/target_env.sh`) gesetzt:

- `Q9SDK`: Q9-SDK-Wurzelverzeichnis (Standard-68k-Binaries: `$Q9SDK/Q9/68K/CMDS_BY/AQQ`, ARM64-Root: `$Q9SDK/DIST/ARM64/Pi400/DD`)
- `Q9_FLUX_68K` / `Q9_FLUX`: Q9-Flux-68k-Verzeichnis (`build/macos/q9.exe`)
- `Q9_TARGET_IMAGE`, `Q9_ROM_IMAGE`, `Q9_TOOLSHED`, `Q9_TARGET_USER`, `Q9_TARGET_PASSWORD`: 68k-Basis-Image, ROM, Disk-Image-Werkzeug und Login (es wird immer auf einer temporären Image-Kopie gearbeitet)
- `Q9_FLUX_PI400` / `Q9_FLUX_ARM64`, `Q9_ARM64_ROOT`, `Q9_ARM64_IMAGE`: ARM64-Emulator (`flux-q9-arm64 --readonly`) und Image

## Beispiele

```sh
# Nur Host-Werkzeuge (iso2kr, kr2iso, xiz)
sh tools/tests/run_tool_tests.sh --target host

# Alle 68k-Werkzeuge in Q9-Flux-68k (auf temporärer Image-Kopie)
Q9SDK=/pfad/zu/Q9SDK sh tools/tests/run_tool_tests.sh --target 68k --json /tmp/q9_68k.json

# ARM64-Werkzeuge (nur lesender DHF-Zugriff)
Q9SDK=/pfad/zu/Q9SDK Q9_FLUX_PI400=/pfad/zu/Q9-Flux-PI400 \
    sh tools/tests/run_tool_tests.sh --target arm64

# Nach Gruppe oder einzelnem Werkzeug filtern
sh tools/tests/run_tool_tests.sh --target 68k --group SYSTEM --tool dir --tool grep
```

## Exit-Codes

- `0`: alle ausgeführten Prüfungen bestanden (`PASS`, `START-ONLY` oder `SKIP`)
- `1`: mindestens ein Werkzeug fehlgeschlagen (`FAIL`)
- `2`: ungültige Argumente oder leere Werkzeugauswahl

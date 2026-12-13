"""Select canonical utility sources by the available Q9 service ABI."""
import json
from pathlib import Path


def commands(*, native):
    manifest = json.loads(Path(__file__).with_name('commands.json').read_text())
    return {name: item for name, item in manifest.items()
            if native or not item.get('native_only')}

"""Run the native-browser event loop with simulated WINMAN and filesystem services."""

import os
from pathlib import Path
import subprocess
import tempfile

tests = Path(__file__).resolve().parent
tools = tests.parents[2]
q9os = Path(os.environ.get('Q9_OS_ROOT', tools.parent / 'Q9-OS')).resolve()
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'browse'
    includes = [tools / 'ports/common/include', q9os / 'include', q9os / 'kernel/native',
                q9os / 'lib/q9rt/native']
    subprocess.run([os.getenv('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=address,undefined',
                    *(arg for path in includes for arg in ('-idirafter', str(path))),
                    str(tests / 'browse_test.c'), '-o', str(exe)], check=True)
    subprocess.run([exe], check=True, timeout=10)

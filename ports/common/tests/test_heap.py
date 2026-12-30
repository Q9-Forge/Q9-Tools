#!/usr/bin/env python3
"""Compile and run heap_test.c on the build host."""
from pathlib import Path
import os
import subprocess
import tempfile

here = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix='q9-heap-') as folder:
    program = Path(folder)/'heap'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    here/'heap_test.c', '-o', program], check=True)
    subprocess.run([program], check=True)

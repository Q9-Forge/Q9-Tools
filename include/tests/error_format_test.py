#!/usr/bin/env python3
"""Check OS-9000 group:number formatting, including nonzero groups and bounds."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
cc = os.environ.get('Q9A_HOST_CC') or (subprocess.check_output(['xcrun', '--find', 'clang'], text=True).strip() if sys.platform == 'darwin' else 'cc')
with tempfile.TemporaryDirectory() as temporary:
    folder = Path(temporary)
    source = folder / 'format.c'
    source.write_text('''#include <stdio.h>
#include "q9_error.h"
int main(void) {
    unsigned long errors[] = {0, 216, 0x00070001UL, 0x00140016UL, 0x00670008UL, 0xffffffffUL};
    unsigned int i;
    for (i=0;i<sizeof(errors)/sizeof(errors[0]);i++)
        printf(Q9_ERROR_FORMAT "\\n", Q9_ERROR_ARGS(errors[i]));
    return 0;
}
''')
    executable = folder / 'format'
    subprocess.run([cc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-I'+str(root/'include'), str(source), '-o', str(executable)], check=True)
    result = subprocess.check_output([str(executable)], text=True).splitlines()
    assert result == ['000:000', '000:216', '007:001', '020:022', '103:008', '65535:65535'], result
print('PASS grouped error format: zero, common, Internet, POSIX, processor and full-width fields')

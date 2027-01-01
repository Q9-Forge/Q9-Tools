#!/usr/bin/env python3
"""Type UTF-8 text into qe on a pseudo terminal and compare the saved files with a text model.

python3 APPS/qe/test_utf8.py
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import pty
import random
import select
import subprocess
import tempfile
import time

HERE = Path(__file__).resolve().parent
SOURCES = ('editor.c', 'terminal.c', 'syntax.c', 'config.c')
LETTERS = ('a', 'z', ' ', 'ä', 'Ö', 'ß', '€', '😀')
LEFT, RIGHT, HOME, END, DELETE = '\x1b[D', '\x1b[C', '\x1b[H', '\x1b[F', '\x1b[3~'
BACKSPACE, OVERWRITE, UNDO, SAVE, QUIT = '\x7f', '\x0f', '\x1a', '\x13', '\x11'
RUNS, EDITS, WORKERS, TIMEOUT = 40, 400, 4, 30


def edit(qe, work, name, keys, text=''):
    """Open a file with the text, press the keys, save, and return the file."""
    path = work/name
    path.write_text(text, encoding='utf-8')
    data = keys if isinstance(keys, bytes) else keys.encode()
    data += (SAVE + QUIT).encode()
    master, slave = pty.openpty()
    env = dict(os.environ, HOME=str(work), TERM='xterm', LANGUAGE='en')
    with subprocess.Popen([qe, str(path)], stdin=slave, stdout=slave, stderr=subprocess.PIPE, env=env) as child:
        os.close(slave)
        limit = time.monotonic() + TIMEOUT
        started = False
        while child.poll() is None:
            assert time.monotonic() < limit, f'{name}: no exit'
            ready, writable, _ = select.select([master], [master] if data and started else [], [], .05)
            if ready:
                try:
                    os.read(master, 65536)
                except OSError:
                    break
                started = True
            if writable:
                data = data[os.write(master, data[:256]):]
        errors = child.stderr.read()
        assert child.wait(TIMEOUT) == 0, (name, errors.decode(errors='replace')[-2000:])
    os.close(master)
    return path.read_bytes()


def random_line(qe, work, seed):
    pick = random.Random(seed)
    line, at, insert, keys = [], 0, True, []
    for _ in range(EDITS):
        action = pick.choice(['type']*8 + [LEFT, LEFT, RIGHT, HOME, END, DELETE, BACKSPACE, BACKSPACE, OVERWRITE])
        if action == 'type':
            action = pick.choice(LETTERS)
            line[at:at if insert else at + 1] = [action]
            at += 1
        elif action == LEFT:
            at = max(at - 1, 0)
        elif action == RIGHT:
            if at == len(line):
                continue            # qe moves on into the empty space behind the line
            at += 1
        elif action == HOME:
            at = 0
        elif action == END:
            at = len(line)
        elif action == DELETE:
            del line[at:at + 1]
        elif action == BACKSPACE:
            if at:
                at -= 1
                del line[at]
        else:
            insert = not insert
        keys.append(action)
    result = edit(qe, work, f'random{seed}.txt', ''.join(keys))
    assert result.rstrip(b'\r\n') == ''.join(line).encode(), (seed, result, ''.join(line))


def main():
    with tempfile.TemporaryDirectory(prefix='qe-utf8-') as folder:
        work = Path(folder)
        qe = work/'qe'
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                        '-Wno-deprecated-declarations', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                        *(HERE/s for s in SOURCES), '-o', qe], check=True)
        cases = {
            'typed': ('äöüß', '', 'äöüß'),
            'undo takes a whole character': ('xä' + UNDO, '', 'x'),
            'split between umlauts': ('ää' + LEFT + '\r', '', 'ä\nä'),
            'copy over an umlaut': ('\x01\x03' + HOME + OVERWRITE + '\x16', 'äb\n', None),
        }
        for name, (keys, text, expected) in cases.items():
            result = edit(qe, work, 'case.txt', keys, text)
            result.decode('utf-8')
            if expected is not None:
                assert result.decode().rstrip('\n') == expected, (name, result)
        # An incomplete character stays a byte of its own, and the next key still counts.
        assert edit(qe, work, 'broken.txt', b'\xc3b' + LEFT.encode()*2 + b'x').rstrip(b'\n') == b'x\xc3b'
        with ThreadPoolExecutor(WORKERS) as pool:
            for job in [pool.submit(random_line, qe, work, seed) for seed in range(RUNS)]:
                job.result()
    print(f'PASS qe UTF-8 editing: {RUNS} random sessions with {EDITS} edits each; ASan/UBSan')


if __name__ == '__main__':
    main()

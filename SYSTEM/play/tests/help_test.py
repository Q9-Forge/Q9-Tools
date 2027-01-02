"""Check that play help prints complete lines before the next Q9 prompt."""

import argparse
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def verify(os_root, build, work):
    sys.path[:0] = [str(os_root / 'kernel/ports/x86_64'),
                   str(os_root / 'tools/image/x86')]
    from test_disk import START, exchange, fat, prepare

    root = build / 'rootfs'
    files = {path.relative_to(root).as_posix(): path.read_bytes()
             for path in (root / 'Q9X64').rglob('*') if path.is_file()}
    disk = work / 'disk.img'
    prepare(disk)
    with fat(files, work).open('rb') as source, disk.open('r+b') as target:
        partition = int.from_bytes(source.read(512)[454:458], 'little')
        source.seek(partition * 512)
        target.seek(START * 512)
        shutil.copyfileobj(source, target)

    command = [
        'qemu-system-x86_64', '-cpu', 'max', '-m', '1024', '-nodefaults',
        '-device', 'VGA', '-usb',
        '-drive', f'file={build}/q9-usb.img,if=none,id=usb,format=raw,readonly=on',
        '-device', 'usb-storage,drive=usb,bootindex=1', '-device', 'ich9-ahci,id=sata',
        '-drive', f'file={disk},if=none,id=disk,format=raw',
        '-device', 'ide-hd,drive=disk,bus=sata.0',
        '-display', 'none', '-serial', 'stdio', '-nic', 'none', '-no-reboot',
    ]
    with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as vm:
        try:
            exchange(vm, timeout=60)
            output = exchange(vm, 'play -?')
            # exchange maps CR to LF. Each CRLF therefore appears as two LFs.
            assert b'[filename.wav]\n\n       play -l | play -w filename.wav\n\n' in output, output
            assert b'sample (-w).\n\nq9$ ' in output, output
        finally:
            vm.terminate()
    print('PASS play help keeps its last line above the Q9 prompt')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('q9_os', type=Path)
    parser.add_argument('build', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='q9-play-help-') as directory:
        verify(args.q9_os.resolve(), args.build.resolve(), Path(directory))

"""Boot Q9 with HDA and exercise playback through both output syntaxes."""

import argparse
from array import array
from io import BytesIO
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import wave


def fixture_wav():
    data = BytesIO()
    with wave.open(data, 'wb') as stream:
        stream.setparams((1, 2, 24000, 0, 'NONE', 'not compressed'))
        # A steady test level that is distinguishable from the built-in melody.
        stream.writeframes((24000).to_bytes(2, 'little', signed=True) * 12000)
    return data.getvalue()


def verify(os_root, build, work):
    sys.path[:0] = [str(os_root / 'kernel/ports/x86_64'),
                   str(os_root / 'tools/image/x86')]
    from test_disk import START, exchange, fat, prepare

    root = build / 'rootfs'
    files = {p.relative_to(root).as_posix(): p.read_bytes()
             for p in (root / 'Q9X64').rglob('*') if p.is_file()}
    files['Q9X64/FILES/test.wav'] = fixture_wav()

    disk = work / 'disk.img'
    prepare(disk)
    with fat(files, work).open('rb') as source, disk.open('r+b') as target:
        partition = int.from_bytes(source.read(512)[454:458], 'little')
        source.seek(partition * 512)
        target.seek(START * 512)
        shutil.copyfileobj(source, target)

    recording = work / 'output.wav'
    cmd = [
        'qemu-system-x86_64', '-cpu', 'max', '-m', '1024', '-nodefaults', '-usb',
        '-drive', f'file={build}/q9-usb.img,if=none,id=u,format=raw,readonly=on',
        '-device', 'usb-storage,drive=u,bootindex=1', '-device', 'ich9-ahci,id=sata',
        '-drive', f'if=none,format=raw,file={disk},id=d',
        '-device', 'ide-hd,drive=d,bus=sata.0', '-display', 'none',
        '-serial', 'stdio', '-nic', 'none', '-no-reboot', '-device', 'intel-hda',
        '-audiodev', f'wav,id=output,path={recording},out.frequency=48000',
        '-device', 'hda-output,audiodev=output',
    ]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as vm:
        try:
            startup = exchange(vm, timeout=45)
            assert b'Q9-OS/x86-64' in startup, startup
            for command in (
                'play -o /snd/out/line_out',
                'play -o /snd/out/line_out /dd/FILES/test.wav',
                'play -o lineout',
                'play -o auto',
                'play',
            ):
                result = exchange(vm, command)
                assert not any(error in result for error in (b'play:', b'Usage:', b'Error #',
                                                             b'ended with status')), result

            missing = exchange(vm, 'play -o /snd/out/headphones')
            assert b'cannot open /snd/out/headphones' in missing and b'246' in missing, missing
            for selector in ('phones', 'speaker', 'hdmi'):
                result = exchange(vm, f'play -o {selector}')
                assert b'cannot select output' in result and b'246' in result, result
            invalid = exchange(vm, 'play -o /dd/FILES/test.wav')
            assert b'Usage: play -o' in invalid, invalid
            listing = exchange(vm, 'play -l')
            assert b'lineout active' in listing, listing
        finally:
            vm.terminate()

    # Some QEMU builds leave the RIFF size fields zero when terminated.
    wav = recording.read_bytes()
    assert wav[:4] == b'RIFF' and wav[34:40] == b'\x10\0data', wav[:44]
    samples = array('h', wav[44:])
    if sys.byteorder == 'big':
        samples.byteswap()
    assert samples[::2] == samples[1::2], 'HDA output was not stereo'
    assert any(sample >= 5000 for sample in samples), 'Named WAV playback was not recorded'
    assert any(sample < -500 for sample in samples), 'Test melody was not recorded'
    print('PASS full output paths with melody and WAV, missing headphones, and short selectors')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('q9_os', type=Path, help='Q9-OS checkout with named endpoints')
    parser.add_argument('build', type=Path, help='Native Q9 x86-64 disk build with this play command')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='q9-play-') as tmp:
        verify(args.q9_os.resolve(), args.build.resolve(), Path(tmp).resolve())

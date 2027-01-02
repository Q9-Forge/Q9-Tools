"""Check the window display command with and without a QEMU framebuffer."""

from pathlib import Path
import subprocess
import sys


def check(image, vga, exchange):
    args = [
        "qemu-system-x86_64", "-cpu", "max", "-m", "1024", "-nodefaults", "-usb",
        "-drive", f"file={image},if=none,id=boot,format=raw,readonly=on",
        "-device", "usb-storage,drive=boot,bootindex=1", "-display", "none",
        "-serial", "stdio", "-nic", "none", "-no-reboot",
    ]
    if vga:
        args += ["-device", "VGA"]
    with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as vm:
        try:
            exchange(vm, timeout=40)
            result = exchange(vm, "window /w1 display")
            if vga:
                assert b"Framebuffer 1920 x 1080 pixels" in result, result
                assert b"Text cell 24 x 45 pixels" in result, result
            else:
                assert b"Framebuffer dimensions unavailable" in result, result
        finally:
            vm.kill()
    print("PASS window display with VGA" if vga else "PASS window display without VGA")


if __name__ == "__main__":
    image = Path(sys.argv[1]).resolve()
    sys.path.insert(0, str(Path(sys.argv[2]) / "tools/image/x86"))
    from test_usb import exchange

    for vga in (True, False):
        check(image, vga, exchange)

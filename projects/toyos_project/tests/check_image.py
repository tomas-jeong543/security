"""Validate a freshly built ToyOS disk image and optionally boot it in QEMU."""
import argparse
import json
from pathlib import Path
import socket
import subprocess
import tempfile
import time

BOOT_BYTES = 32768
KERNEL_BYTES = 40960


def check_image(directory):
    boot = (directory / "boot12.bin").read_bytes()
    kernel = (directory / "kernel.bin").read_bytes()
    padded = (directory / "kernel_padded.bin").read_bytes()
    image = (directory / "os12.img").read_bytes()
    if len(boot) != BOOT_BYTES or boot[510:512] != b"\x55\xaa":
        raise RuntimeError("Invalid boot stage size or BIOS signature")
    if not 0 < len(kernel) <= KERNEL_BYTES:
        raise RuntimeError("Kernel size is outside the loader's capacity")
    if padded != kernel.ljust(KERNEL_BYTES, b"\0"):
        raise RuntimeError("Kernel padding does not match the binary")
    if image != boot + padded:
        raise RuntimeError("Image differs from the expected boot/kernel layout")
    print(f"Image check PASS: {len(image)} bytes, kernel {len(kernel)} bytes")


def qmp_command(stream, name, arguments=None):
    request = {"execute": name}
    if arguments is not None:
        request["arguments"] = arguments
    stream.write(json.dumps(request).encode() + b"\n")
    while True:
        line = stream.readline()
        if not line:
            raise RuntimeError("QEMU closed QMP connection")
        response = json.loads(line)
        if "error" in response:
            raise RuntimeError(response["error"])
        if "return" in response:
            return response["return"]


def boot_check(image):
    with tempfile.TemporaryDirectory(prefix="toyos-") as tmp:
        path = Path(tmp)
        monitor = path / "qmp.sock"
        dump = path / "vga.bin"
        command = [
            "qemu-system-x86_64", "-accel", "tcg", "-m", "32M",
            "-drive", f"file={image},format=raw,if=ide,snapshot=on",
            "-display", "none", "-serial", "none", "-monitor", "none",
            "-qmp", f"unix:{monitor},server=on,wait=off", "-no-reboot",
        ]
        with subprocess.Popen(command, stdout=subprocess.DEVNULL) as proc:
            try:
                deadline = time.monotonic() + 30
                with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as connection:
                    while True:
                        if proc.poll() is not None or time.monotonic() >= deadline:
                            raise RuntimeError("QEMU did not start its monitor")
                        try:
                            connection.connect(str(monitor))
                            break
                        except (FileNotFoundError, ConnectionRefusedError):
                            time.sleep(0.1)
                    connection.settimeout(3)
                    with connection.makefile("rwb", buffering=0) as stream:
                        if "QMP" not in json.loads(stream.readline()):
                            raise RuntimeError("Missing QMP greeting")
                        qmp_command(stream, "qmp_capabilities")
                        screen = ""
                        while time.monotonic() < deadline and proc.poll() is None:
                            qmp_command(stream, "pmemsave", {
                                "val": 0xB8000, "size": 4000, "filename": str(dump)
                            })
                            screen = dump.read_bytes()[::2].decode("ascii", errors="replace")
                            if all(s in screen for s in ("Kernel started", "KeyBoard IRQ ready", "Toy_OS> ")):
                                print("Boot smoke PASS: kernel and shell prompt reached")
                                return
                            time.sleep(0.25)
                        raise RuntimeError(f"Expected VGA markers not found: {screen.rstrip()!r}")
            finally:
                if proc.poll() is None:
                    proc.terminate()
                    try:
                        proc.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                        proc.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--boot", action="store_true", help="also boot with QEMU")
    args = parser.parse_args()
    directory = Path(__file__).resolve().parent.parent
    check_image(directory)
    if args.boot:
        boot_check(directory / "os12.img")


if __name__ == "__main__":
    main()


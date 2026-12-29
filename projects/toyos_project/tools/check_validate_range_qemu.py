"""Boot real Stage 1 + isolated range suite using QEMU isa-debug-exit."""
import argparse
from pathlib import Path
import subprocess
from boot_target_image import config

CASES = (
    "single usable entry", "unsorted adjacent entries", "gap",
    "reserved overlap", "touching boundary", "disabled/empty reserved ignored",
    "disabled usable rejected", "64-bit end above 4GiB",
    "64-bit high base rejected", "64-bit overflow even on disabled descriptor",
    "32-bit request overflow", "zero request length", "empty map",
    "ACPI entry rejected", "overlapping usable entries", "high reserved ignored",
    "reserved extent crosses 4GiB", "zero-length usable rejected",
)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("--qemu", default="qemu-system-i386")
    args = parser.parse_args()
    c = config(args.directory)
    stage1 = (args.directory / "stage1.bin").read_bytes()
    suite = (args.directory / "validate-range.bin").read_bytes()
    assert len(stage1) == c["BOOT_SECTOR_BYTES"]
    assert len(suite) == c["BOOT_STAGE2_LOAD_SECTORS"] * c["BOOT_SECTOR_BYTES"]
    image = args.directory / "validate-range.img"
    image.write_bytes((stage1 + suite).ljust(c["BOOT_IMAGE_BYTES"], b"\0"))
    result = subprocess.run([
        args.qemu, "-machine", "pc", "-m", "32M",
        "-drive", f"file={image.resolve()},format=raw,if=ide",
        "-boot", "c", "-display", "none", "-serial", "none",
        "-monitor", "none", "-no-reboot", "-no-shutdown",
        "-device", "isa-debug-exit,iobase=0xf4,iosize=0x04",
    ], timeout=20, check=False)
    if result.returncode != (0x10 << 1 | 1):
        index = (result.returncode >> 1) - 0x20
        if result.returncode & 1 and 1 <= index <= len(CASES):
            raise SystemExit(f"FAIL case {index}: {CASES[index - 1]}")
        raise SystemExit(f"Unexpected QEMU exit status {result.returncode}")
    for index, case in enumerate(CASES, 1):
        print(f"PASS {index:02d}: {case}")
    print(f"validate_range: {len(CASES)} passed (actual real-mode helper)")

if __name__ == "__main__":
    main()

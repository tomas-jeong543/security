"""Pack and validate isolated TODO-02 images. No third-party dependencies."""
import argparse
from pathlib import Path
import re
import struct
import subprocess
import zlib

def require(condition, message):
    if not condition:
        raise ValueError(message)

def config(directory):
    text = (directory / "boot_config.h").read_text()
    c = {name: int(value, 0) for name, value in re.findall(
        r"^#define (BOOT_\w+) (0x[0-9A-Fa-f]+|[0-9]+)$", text, re.M)}
    inc = {name: int(value, 0) for name, value in re.findall(
        r"^%define (BOOT_\w+) (0x[0-9A-Fa-f]+|[0-9]+)$",
        (directory / "boot_config.inc").read_text(), re.M)}
    ld = {name: int(value, 0) for name, value in re.findall(
        r"^(BOOT_\w+) = (0x[0-9A-Fa-f]+|[0-9]+);$",
        (directory / "boot_config.ld").read_text(), re.M)}
    require(c == inc == ld, "C/NASM/linker constants differ")
    sector = c["BOOT_SECTOR_BYTES"]
    require(sector == 512, "sector size")
    require(c["BOOT_STAGE2_ADDR"] == c["BOOT_STAGE1_ADDR"] + sector, "Stage2 load address")
    require(c["BOOT_STAGE2_SECTORS"] + 1 == c["BOOT_HEADER_LBA"] ==
            c["BOOT_STAGE2_LOAD_SECTORS"], "Stage2/header layout")
    require(c["BOOT_HEADER_ADDR"] == c["BOOT_STAGE2_ADDR"] +
            c["BOOT_STAGE2_SECTORS"] * sector, "header RAM address")
    require(c["BOOT_STAGE2_ADDR"] + c["BOOT_STAGE2_LOAD_SECTORS"] * sector <= 0x10000,
            "Stage1 transfer crosses physical 64KiB boundary")
    require(c["BOOT_KERNEL_LBA"] == c["BOOT_HEADER_LBA"] + 1, "kernel LBA")
    require(c["BOOT_KERNEL_MAX_BYTES"] == c["BOOT_KERNEL_SECTORS"] * sector, "kernel limit")
    require(c["BOOT_STAGE2_MAX_BYTES"] == c["BOOT_STAGE2_SECTORS"] * sector, "stage2 limit")
    require(c["BOOT_IMAGE_BYTES"] == (c["BOOT_KERNEL_LBA"] + c["BOOT_KERNEL_SECTORS"]) * sector,
            "image size")
    require(c["BOOT_INFO_WIRE_BYTES"] == c["BOOT_INFO_HEADER_BYTES"] +
            c["BOOT_INFO_MAX_ENTRIES"] * c["BOOT_E820_ENTRY_BYTES"], "BootInfo wire size")
    require(c["BOOT_INFO_WIRE_BYTES"] + c["BOOT_E820_ENTRY_BYTES"] <= c["BOOT_INFO_BYTES"],
            "missing E820 scratch")
    require(c["BOOT_INFO_ADDR"] + c["BOOT_INFO_BYTES"] == c["BOOT_A20_LOW"], "BootInfo layout")
    require(c["BOOT_A20_HIGH"] - c["BOOT_A20_LOW"] == 1 << 20, "A20 aliases")
    require(c["BOOT_KERNEL_LOAD_ADDR"] + c["BOOT_KERNEL_MAX_BYTES"] <= c["BOOT_GUARD_START"],
            "kernel load overlaps guard")
    require(c["BOOT_CHUNK_SECTORS"] * sector == 32768 and c["BOOT_READ_ATTEMPTS"] == 5,
            "transfer policy")
    require(c["BOOT_E820_CALL_LIMIT"] == 512, "E820 call budget")
    return c

def crc32(raw):
    return zlib.crc32(raw) & 0xFFFFFFFF

def check_stages(c, stage1, stage2):
    require(len(stage1) == c["BOOT_SECTOR_BYTES"] and stage1[-2:] == b"\x55\xaa",
            "Stage1 size/signature")
    require(len(stage2) == c["BOOT_STAGE2_MAX_BYTES"], "Stage2 size")
    gdt = struct.pack("<QQQ", 0, 0x00CF9A000000FFFF, 0x00CF92000000FFFF)
    require(c["BOOT_CODE_SEL"] == 8 and c["BOOT_DATA_SEL"] == 16, "selectors")
    pos = stage2.find(gdt)
    require(pos >= 0 and stage2.find(gdt, pos+1) == -1, "GDT descriptor bytes")
    require((c["BOOT_STAGE2_ADDR"] + pos) % 8 == 0, "GDT alignment")
    require(stage2[pos+24:pos+30] ==
            struct.pack("<HI", 23, c["BOOT_STAGE2_ADDR"] + pos), "GDTR limit/base")

def make_image(c, stage1, stage2, raw):
    check_stages(c, stage1, stage2)
    require(0 < len(raw) <= c["BOOT_KERNEL_MAX_BYTES"], "kernel raw size")
    header = struct.pack("<III", c["BOOT_KERNEL_MAGIC"], len(raw), crc32(raw))
    header = header.ljust(c["BOOT_SECTOR_BYTES"], b"\0")
    return stage1 + stage2 + header + raw.ljust(c["BOOT_KERNEL_MAX_BYTES"], b"\0")

def check_image(c, image):
    sector = c["BOOT_SECTOR_BYTES"]
    header_off = c["BOOT_HEADER_LBA"] * sector
    raw_off = c["BOOT_KERNEL_LBA"] * sector
    require(len(image) == c["BOOT_IMAGE_BYTES"], "image length")
    check_stages(c, image[:sector], image[sector:header_off])
    magic, raw_size, crc = struct.unpack_from("<III", image, header_off)
    require(magic == c["BOOT_KERNEL_MAGIC"], "header magic")
    require(0 < raw_size <= c["BOOT_KERNEL_MAX_BYTES"], "header raw size")
    require(not any(image[header_off+12:raw_off]), "header padding")
    raw = image[raw_off:raw_off+raw_size]
    require(crc32(raw) == crc, "raw CRC mismatch")
    require(not any(image[raw_off+raw_size:]), "kernel padding")
    return raw

def check_elf(c, directory, raw):
    symbols = {}
    output = subprocess.check_output(["nm", "-n", str(directory/"kernel.elf")], text=True)
    for line in output.splitlines():
        fields = line.split()
        if len(fields) == 3:
            symbols[fields[2]] = int(fields[0], 16)
    require(symbols["kernel_entry"] == symbols["__kernel_start"] ==
            c["BOOT_KERNEL_LOAD_ADDR"], "entry offset")
    require(symbols["__kernel_file_end"] - symbols["__kernel_start"] == len(raw),
            "linker file size vs objcopy")
    require(symbols["__kernel_file_end"] <= symbols["__bss_start"] <= symbols["__bss_end"] <=
            c["BOOT_GUARD_START"], "BSS/guard layout")
    require(symbols["__stack_bottom"] == c["BOOT_STACK_BOTTOM"] and
            symbols["__stack_top"] == c["BOOT_STACK_TOP"], "stack layout")

def self_test(c):
    require(crc32(b"123456789") == 0xCBF43926, "CRC standard vector")
    # Synthetic fixtures test the host image tooling, not BIOS assembly.
    s1 = bytes(c["BOOT_SECTOR_BYTES"]-2) + b"\x55\xaa"
    gdt = struct.pack("<QQQHI", 0, 0x00CF9A000000FFFF, 0x00CF92000000FFFF,
                      23, c["BOOT_STAGE2_ADDR"])
    s2 = gdt.ljust(c["BOOT_STAGE2_MAX_BYTES"], b"\0")
    raw = bytes(range(256))*300  # >64KiB
    image = make_image(c, s1, s2, raw)
    require(check_image(c, image) == raw, "round trip")
    require(check_image(c, make_image(c, s1, s2, b"x"*c["BOOT_KERNEL_MAX_BYTES"])) ==
            b"x"*c["BOOT_KERNEL_MAX_BYTES"], "max size")
    header = c["BOOT_HEADER_LBA"]*c["BOOT_SECTOR_BYTES"]
    payload = c["BOOT_KERNEL_LBA"]*c["BOOT_SECTOR_BYTES"]
    for name, idx in [("signature", 510), ("GDT", 512+8), ("magic", header),
                      ("header padding", header+12), ("CRC", header+8),
                      ("raw", payload+65536), ("padding", payload+len(raw))]:
        damaged = bytearray(image)
        damaged[idx] ^= 1
        try:
            check_image(c, damaged)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted damage: "+name)
    for size in (0, c["BOOT_KERNEL_MAX_BYTES"]+1):
        try:
            make_image(c, s1, s2, b"x"*size)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted invalid kernel size")
        damaged = bytearray(image)
        struct.pack_into("<I", damaged, header+4, size)
        try:
            check_image(c, damaged)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted invalid header size")
    print("Boot target host image tests PASS (CRC vector, boundaries, damage rejection; synthetic fixtures)")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=["pack", "check", "self-test"])
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    c = config(args.directory)
    if args.action == "self-test":
        self_test(c)
        return
    root = args.directory
    raw = (root/"kernel.bin").read_bytes()
    check_elf(c, root, raw)
    expected = make_image(c, (root/"stage1.bin").read_bytes(), (root/"stage2.bin").read_bytes(), raw)
    path = root/"os12-target.img"
    if args.action == "pack":
        require(check_image(c, expected) == raw, "generated image validation")
        tmp = path.with_suffix(".img.tmp")
        tmp.write_bytes(expected)
        tmp.replace(path)
    else:
        image = path.read_bytes()
        require(check_image(c, image) == raw, "kernel image equality")
        require(image == expected, "image differs from approved inputs")
    print("Boot target image PASS:", path, c["BOOT_IMAGE_BYTES"], "bytes (not a boot test)")

if __name__ == "__main__":
    main()

"""Build an isolated Ring0 HAL test image using the existing TODO-02 bootloader."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build/boot-target/hal-test"
HAL = ROOT / "src/l1_hal"

def run(cmd):
    subprocess.run([str(x) for x in cmd], cwd=ROOT, check=True)

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--qemu", default="qemu-system-i386")
    p.add_argument("--cc", default="gcc")
    p.add_argument("--nasm", default="nasm")
    p.add_argument("--timeout", type=float, default=15)
    group = p.add_mutually_exclusive_group()
    group.add_argument("--irq-only", action="store_true", help="Run HAL-T02 independently of unfinished HAL APIs")
    group.add_argument("--paging-only", action="store_true", help="Run original HAL-T03 independently of unfinished HAL APIs")
    group.add_argument("--atomic-only", action="store_true", help="Run original HAL-T01-b/c independently of unfinished HAL APIs")
    group.add_argument("--descriptor-only", action="store_true", help="Run HAL-T01-d independently")
    args = p.parse_args()
    build = BUILD / "irq-only" if args.irq_only else BUILD / "paging-only" if args.paging_only else BUILD / "atomic-only" if args.atomic_only else BUILD / "descriptor-only" if args.descriptor_only else BUILD
    build.mkdir(parents=True, exist_ok=True)
    flags = ["-m32", "-march=i386", "-mpreferred-stack-boundary=2", "-mincoming-stack-boundary=2",
             "-std=c11", "-ffreestanding", "-fno-pie", "-fno-pic", "-fno-stack-protector",
             "-fno-asynchronous-unwind-tables", "-Wall", "-Wextra", "-Werror", "-Isrc"]
    if args.irq_only:
        flags.append("-DHAL_IRQ_ONLY")
    elif args.paging_only:
        flags.append("-DHAL_PAGING_ONLY")
    elif args.atomic_only:
        flags.append("-DHAL_ATOMIC_ONLY")
    # Compile the actual target contract first, even where QEMU is absent.
    test_obj = build / "test_hal_ring0.bin.o"
    try:
        run([args.cc, *flags, "-c", ROOT/("tests/hal/test_descriptor_ring0.c" if args.descriptor_only else "tests/hal/test_hal_ring0.c"), "-o", test_obj])
    except subprocess.CalledProcessError:
        print("RED BUILD: target CPU API not ready or test kernel compilation failed")
        return 1
    for executable in (args.nasm, args.qemu):
        if not shutil.which(executable):
            print("NOT RUN: missing tool:", executable)
            return 2
    try:
        run(["make", "boot-target-config", "build/boot-target/stage1.bin",
             "build/boot-target/stage2.bin", "build/boot-target/kernel_entry.o"])
        for name in ("boot_config.h", "boot_config.inc", "boot_config.ld", "stage1.bin", "stage2.bin"):
            shutil.copyfile(ROOT/"build/boot-target"/name, build/name)
        objects = [test_obj, ROOT/"build/boot-target/kernel_entry.o"]
        asm_sources = sorted(HAL.glob("*.asm")) + [ROOT/"tests/hal/ring0_fixture.asm"]
        c_sources = [x for x in sorted(HAL.glob("cpu*.c")) if not x.name.endswith(".skeleton.c")]
        c_sources.append(HAL/"vga_hw.c")
        for i, src in enumerate(asm_sources):
            obj = build/f"asm-{i}.bin.o"
            run([args.nasm, "-f", "elf32", src, "-o", obj])
            objects.append(obj)
        for i, src in enumerate(c_sources):
            obj = build/f"c-{i}.bin.o"
            run([args.cc, *flags, "-c", src, "-o", obj])
            objects.append(obj)
        run(["ld", "-m", "elf_i386", "-T", "src/boot/target/linker.ld", *objects, "-o", build/"kernel.elf"])
        run(["objcopy", "-O", "binary", build/"kernel.elf", build/"kernel.bin"])
        run([sys.executable, "tools/boot_target_image.py", "pack", build])
    except subprocess.CalledProcessError:
        print("RED BUILD: target image or HAL symbol/link failure")
        return 1
    img = (build/"os12-target.img").relative_to(ROOT)
    trace = (build/"qemu-trace.log").relative_to(ROOT)
    trace.unlink(missing_ok=True)
    progress = (build/"qemu-progress.log").relative_to(ROOT)
    progress.unlink(missing_ok=True)
    try:
        result = subprocess.run([args.qemu, "-machine", "pc", "-m", "32M", "-display", "none",
                                 "-serial", "null", "-monitor", "none", "-no-reboot",
                                 "-drive", f"format=raw,file={img},if=ide,snapshot=on", "-boot", "c",
                                 "-device", "isa-debug-exit,iobase=0xf4,iosize=0x04",
                                 "-d", "int,cpu_reset,guest_errors", "-D", str(trace),
                                 "-debugcon", f"file:{progress}"],
                                cwd=ROOT, timeout=args.timeout, stdin=subprocess.DEVNULL,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                start_new_session=True)
        if result.stdout:
            print(result.stdout.decode(errors="replace"))
    except subprocess.TimeoutExpired:
        print("RED: QEMU timeout (boot failure, unexpected halt or test did not finish)")
        if progress.exists():
            import re
            guest = re.search(r"F([0-9A-F]{2})\n$", progress.read_text(errors="replace"))
            if guest:
                print(f"Guest completed with status 0x{guest.group(1)}; QEMU host exit failed")
        print(f"QEMU trace: {trace}")
        if progress.exists():
            print("Guest progress:", progress.read_text(errors="replace"))
        if trace.exists():
            with trace.open("rb") as log:
                log.seek(max(0, trace.stat().st_size - 4096))
                print(log.read().decode(errors="replace"))
        return 1
    if result.returncode == 33:
        print("PASS: Ring0 HAL-T02 IRQ fixture" if args.irq_only else
              "PASS: Ring0 HAL-T03 paging fixture (T03-a through T03-d)" if args.paging_only else
              "PASS: Ring0 HAL-T01 atomic fixture (T01-b/c)" if args.atomic_only else
              "PASS: Ring0 HAL-T01-d descriptor fixture" if args.descriptor_only else
              "PASS: Ring0 HAL fixture")
        return 0
    print(f"RED: QEMU exit={result.returncode}; expected 33 (guest success 0x10)")
    if result.returncode > 0 and result.returncode & 1:
        print(f"Guest status candidate: 0x{result.returncode >> 1:02X}")
    return 1

if __name__ == "__main__":
    sys.exit(main())

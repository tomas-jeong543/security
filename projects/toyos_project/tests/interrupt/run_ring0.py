"""Reuse the TODO-02 image/boot configuration; actual candidate L2 and HAL."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from run_host import sources

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build/boot-target/interrupt-test/ring0"

def run(*cmd):
    subprocess.run([str(x) for x in cmd], cwd=ROOT, check=True)

def main():
    global BUILD
    p=argparse.ArgumentParser()
    p.add_argument("--cc",default="gcc")
    p.add_argument("--nasm",default="nasm")
    p.add_argument("--qemu",default="qemu-system-i386")
    p.add_argument("--timeout",type=float,default=20)
    p.add_argument("--case",choices=("normal","descriptors","page-fault","double-fault","double-fault-delivery"),default="normal")
    a=p.parse_args()
    if a.case!="normal":
        BUILD=BUILD.parent/a.case
    normal_fixture=a.case in ("normal","descriptors")
    fixture="tests/interrupt/test_ring0.c" if normal_fixture else "tests/interrupt/test_fatal_ring0.c"
    BUILD.mkdir(parents=True,exist_ok=True)
    flags=["-m32","-march=i386","-std=gnu11","-mpreferred-stack-boundary=2",
           "-mincoming-stack-boundary=2","-ffreestanding","-fno-pie","-fno-pic",
           "-fno-stack-protector","-fno-asynchronous-unwind-tables","-Wall","-Wextra","-Werror","-Isrc"]
    try:
        run(a.cc,*flags,*(["-DIE_TEST_DOUBLE_FAULT"] if a.case=="double-fault" else ["-DIE_TEST_DOUBLE_FAULT_DELIVERY"] if a.case=="double-fault-delivery" else ["-DIE_TEST_DESCRIPTOR_ONLY"] if a.case=="descriptors" else []),
            "-c",fixture,"-o",BUILD/"probe.o")
    except (OSError,subprocess.CalledProcessError):
        print("ERROR BUILD: Ring0 C test fixture");return 2
    for tool in (a.nasm,a.qemu,"ld","objcopy"):
        if not shutil.which(tool):
            print("NOT RUN: missing",tool);return 2
    try:
        run("make","boot-target-config","build/boot-target/stage1.bin",
            "build/boot-target/stage2.bin","build/boot-target/kernel_entry.o",
            f"NASM={a.nasm}")
        for name in ("boot_config.h","boot_config.inc","boot_config.ld","stage1.bin","stage2.bin"):
            shutil.copyfile(ROOT/"build/boot-target"/name,BUILD/name)
        objects=[BUILD/"probe.o",ROOT/"build/boot-target/kernel_entry.o"]
        hal=ROOT/"src/l1_hal"
        c_files=[*sources(),*(x for x in sorted(hal.glob("*.c")) if not x.name.endswith(".skeleton.c")),
                 ROOT/"src/l2_core/keyboard.c",ROOT/"src/l2_core/console.c",
                 ROOT/"src/l3_services/shell.c"]
        # Keep legacy IRQ dispatcher available only while legacy ASM uses it.
        if (ROOT/"src/l2_core/irq_dispatch.c").exists():
            c_files.append(ROOT/"src/l2_core/irq_dispatch.c")
        asm_files=[*sorted(hal.glob("*.asm")),ROOT/"src/l2_core/interrupt_stub.asm",
                   *( [ROOT/"tests/interrupt/ring0_probe.asm"] if normal_fixture else [])]
        for i,src in enumerate(c_files):
            obj=BUILD/f"c{i}.o";run(a.cc,*flags,"-c",src,"-o",obj);objects.append(obj)
        for i,src in enumerate(asm_files):
            obj=BUILD/f"a{i}.o";run(a.nasm,"-DTOYOS_INTERRUPT_CANDIDATE=1","-Isrc/","-f","elf32",src,"-o",obj);objects.append(obj)
        run("ld","-m","elf_i386","--wrap=interrupt_dispatch",
            "--wrap=keyboard_handler" if normal_fixture else "--wrap=cpu_halt_forever",
            "-T","src/boot/target/linker.ld",
            *objects,"-o",BUILD/"kernel.elf")
        run("objcopy","-O","binary",BUILD/"kernel.elf",BUILD/"kernel.bin")
        run(sys.executable,"tools/boot_target_image.py","pack",BUILD)
    except (OSError,subprocess.CalledProcessError):
        print("ERROR BUILD: Ring0 image/link contract");return 2
    trace=BUILD/"qemu-trace.log"
    try:
        result=subprocess.run([a.qemu,"-machine","pc","-m","32M","-display","none",
            "-serial","null","-monitor","none","-no-reboot","-boot","c",
            "-drive",f"format=raw,file={BUILD/'os12-target.img'},if=ide,snapshot=on",
            "-device","isa-debug-exit,iobase=0xf4,iosize=0x04",
            "-d","int,cpu_reset,guest_errors","-D",str(trace)],
            cwd=ROOT,timeout=a.timeout,stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired:
        print("RED: Ring0 timeout; see",trace);return 1
    if result.returncode==33:
        print("PASS: Ring0 "+a.case);return 0
    print(f"RED: Ring0 exit={result.returncode}, guest status={result.returncode>>1:#x}; see {trace}")
    return 1

if __name__=="__main__":
    sys.exit(main())

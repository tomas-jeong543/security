"""Ensure type mix-ups fail even with no function bodies linked."""
import os
import subprocess
from pathlib import Path
root = Path(__file__).resolve().parents[1]
cc = [os.environ.get("CC", "gcc"), "-m32", "-march=i386", "-std=c11",
      "-ffreestanding", "-Wall", "-Wextra", "-Werror", "-Isrc", "-fsyntax-only"]
headers = '''
#include "l1_hal/ata.h"
#include "l2_core/process/pcb.h"
#include "l2_core/storage/fd.h"
#include "l2_core/memory/paging.h"
#include "l3_services/fs_service.h"
#include "common/units.h"
#include "l2_core/lifetime_internal.h"
'''
def compile_case(code, valid):
    proc = subprocess.run(cc + ["-x", "c", "-"], cwd=root,
                          input=headers+"void probe(void) { "+code+"; }", text=True,
                          capture_output=True)
    if (proc.returncode == 0) != valid:
        raise SystemExit(code+" unexpected compiler result "+proc.stderr)
compile_case("fd_close((ProcessId){1}, (FileDescriptor){0})", True)
for bad in [
    "fd_close((FileDescriptor){1}, (ProcessId){0})",
    "paging_map(0, (PhysAddr){0}, (VirtAddr){0}, 0)",
    "blocks_to_sectors((PageCount){1}, 0)",
    "bytes_to_pages((SectorCount){1}, 0)",
    "BlockId b = (InodeId){0}; (void)b",
    "SectorId s = (BlockId){0}; (void)s",
    "ProcessId p = (IpcId){0}; (void)p",
    "fs_read((ProcessId){0}, (FileDescriptor){0}, 0, (EntryCount){1}, 0)",
    "PcbExecution e = {0}; (void)e.space",
]:
    compile_case(bad, False)
subprocess.run(cc + ["src/common/units.c"], cwd=root, check=True)
print("DT: 32-bit headers, units and 9 rejected misuse cases PASS")

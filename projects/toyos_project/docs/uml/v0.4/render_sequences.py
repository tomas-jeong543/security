#!/usr/bin/env python3
"""Render editable sequence specifications into accessible SVG (stdlib only)."""
from pathlib import Path
from xml.sax.saxutils import escape

# (sender, receiver, label, kind); self steps are rendered as local calls.
# Dotted arrows represent returns or asynchronous events, not synchronous dependencies.
SPECS = {
"05_sequence_boot": (
    "Boot, initialization and user launch",
    ["BIOS / stage 1", "Stage 2 loader", "Kernel entry", "Kernel Main / services", "L2 core / HAL", "User program"],
    [(0,1,"Load stage 2 + header (EDD)", "call"),
     (1,1,"Read E820 20/24B; validate ranges", "self"),
     (1,1,"Header; 8 × 64-sector reads", "self"),
     (1,1,"CRC32 raw bytes (Real Mode)", "self"),
     (1,1,"A20 + verify; GDT / PM / stack", "self"),
     (1,2,"jump 0x10000; IF=0", "call"),
     (2,2,"Set segments/DF/EBP; zero BSS", "self"),
     (2,3,"kernel_main(BootInfo*)", "call"),
     (3,3,"Validate + copy BootInfo", "self"),
     (3,4,"Init GDT/TSS, IDT / DF path", "call"),
     (3,4,"Init PD/PT; enable PG and WP", "call"),
     (4,3,"OK, or diagnose and halt", "return"),
     (3,4,"Heap / pools, PIC/PIT, IRQ enable", "call"),
     (3,4,"Mount FS; load user image", "call"),
     (3,4,"Build synthetic user frame / READY", "call"),
     (4,5,"CR3 + ESP0; iret to Ring 3", "call")],
    "Any required validation / CRC / A20 / init failure → VGA diagnostic / safe halt; see Activity 15."),
"06_sequence_schedule_syscall": (
    "Syscall, blocking and safe-point context switch",
    ["User A", "L4 dispatcher", "L3 service", "Lock / Wait Queue", "Scheduler + HAL", "User B"],
    [(0,1,"int 0x80 (EAX, EBX)", "call"),
     (1,2,"Validate + copy-in; service", "call"),
     (2,3,"Acquire blocking lock / wait", "call"),
     (3,4,"Enqueue + block atomically", "call"),
     (4,4,"Save A frame / ESP; select B", "self"),
     (4,5,"Switch CR3 + ESP0; restore frame", "call"),
     (5,1,"System call that releases resource", "call"),
     (1,2,"Dispatch B service", "call"),
     (2,3,"Release resource / lock", "call"),
     (3,4,"Wake A; update effective priority", "call"),
     (4,4,"At safe point: evaluate reschedule", "self"),
     (4,4,"Select READY A; restore context", "self"),
     (4,3,"A resumes / rechecks wait condition", "return"),
     (3,2,"Acquired / result", "return"),
     (2,1,"Copy-out / result or negative error", "return"),
     (1,0,"Restore frame; iret", "return")],
    "Kernel preemption only at safe points; scheduler does not acquire Blocking Lock."),
"08_sequence_file": (
    "User file read/write and persistence",
    ["User program", "L4 syscall", "L3 FS service", "Inode / B+ Tree", "Block manager / cache", "ATA HAL / disk"],
    [(0,1,"read/write(fd, buf, n)", "call"),
     (1,2,"Validated args via service / copy-in", "call"),
     (2,2,"Check FD; lock inode; check offset", "self"),
     (2,3,"Logical block → physical block", "call"),
     (3,4,"Lookup node; allocate if write grows", "call"),
     (4,5,"PIO read / write + status", "call"),
     (5,4,"Data or checked failure", "return"),
     (4,3,"Node / data result", "return"),
     (3,2,"Mapping or error", "return"),
     (2,4,"Read data or write-through data + metadata", "call"),
     (4,5,"Read sectors OR write + flush", "call"),
     (5,4,"Completion / failure", "return"),
     (4,2,"Result; invalidate failed cache entry", "return"),
     (2,2,"Update offset; unlock / partial-error rule", "self"),
     (2,1,"Copy-out read data; return byte count", "return"),
     (1,0,"iret with bytes or error", "return")],
    "Write-only allocation/flush steps are conditional. On failure: rollback where possible, mark dirty, recover or RO."),
"09_sequence_ipc": (
    "IPC message delivery and shared memory lifecycle",
    ["Process A", "IPC service via syscall", "IPC Object Mgr", "Scheduler / Lock", "Paging / frame pool", "Process B"],
    [(5,1,"msg_receive(empty, block)", "call"),
     (1,2,"Validate ID; request receive", "call"),
     (2,3,"Register waiter + block B atomically", "call"),
     (0,1,"msg_send(queue, payload)", "call"),
     (1,2,"Copy-in / enqueue FIFO", "call"),
     (2,3,"Wake B", "call"),
     (2,1,"Send result", "return"),
     (1,0,"Return status", "return"),
     (3,2,"B resumes; recheck and dequeue", "return"),
     (2,1,"Receive payload", "return"),
     (1,5,"Copy-out to B", "return"),
     (0,1,"shm_create / attach", "call"),
     (1,2,"Allocate object and refs", "call"),
     (2,4,"Reserve frames / map A", "call"),
     (5,1,"shm_attach(ID)", "call"),
     (1,2,"Validate; add attachment", "call"),
     (2,4,"Map same PA into B", "call"),
     (0,1,"shm_destroy (pending)", "call"),
     (1,2,"Reject new attach; keep live refs", "call"),
     (0,1,"shm_detach (A)", "call"),
     (1,2,"Remove A attachment", "call"),
     (2,4,"Unmap A; retain B reference", "call"),
     (5,1,"shm_detach (B)", "call"),
     (1,2,"Remove final attachment", "call"),
     (2,4,"Unmap, flush, free frames at ref=0", "call")],
    "Existing mappings survive destroy request until last detach. Queue empty/full can also return E_AGAIN.")
}

def draw(name, spec):
    title, participants, steps, note = spec
    W, top, pitch = 1460, 120, 45
    H = top + pitch*len(steps)+105
    xs = [125 + i*(W-250)/(len(participants)-1) for i in range(len(participants))]
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img"><title>{escape(title)}</title>',
        '<defs><marker id="arr" markerWidth="9" markerHeight="8" refX="8" refY="4" orient="auto"><path d="M0 0 L8 4 L0 8" fill="none" stroke="#36536c" stroke-width="1.2"/></marker></defs>',
        '<rect width="100%" height="100%" fill="white"/>',
        f'<text x="{W/2}" y="35" font-family="DejaVu Sans,sans-serif" font-size="24" font-weight="bold" text-anchor="middle" fill="#163a55">ToyOS v0.4 — {escape(title)}</text>']
    for x,p in zip(xs,participants):
        out.append(f'<rect x="{x-108}" y="59" width="216" height="38" rx="5" fill="#edf5fc" stroke="#537895"/><text x="{x}" y="83" font-family="DejaVu Sans,sans-serif" font-size="15" text-anchor="middle" fill="#18364e">{escape(p)}</text><line x1="{x}" y1="97" x2="{x}" y2="{H-75}" stroke="#9fb4c4" stroke-dasharray="5 5"/>')
    for k,(a,b,label,kind) in enumerate(steps):
        y=top+k*pitch+20
        x1,x2=xs[a],xs[b]
        if a==b:
            side = 1 if a<len(xs)-1 else -1
            dx=36*side
            out.append(f'<path d="M{x1} {y-6} h{dx} v14 h{-dx}" fill="none" stroke="#36536c" stroke-width="1.4" marker-end="url(#arr)"/>')
            tx=x1+dx+5*side; anch="start" if side==1 else "end"
            out.append(f'<text x="{tx}" y="{y-10}" font-family="DejaVu Sans,sans-serif" font-size="13" text-anchor="{anch}" fill="#233f55">{escape(label)}</text>')
        else:
            dash=' stroke-dasharray="6 4"' if kind=="return" else ""
            out.append(f'<line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="#36536c" stroke-width="1.5"{dash} marker-end="url(#arr)"/>')
            # White label background improves clarity when the arrow crosses participant lifelines
            tx=(x1+x2)/2
            out.append(f'<text x="{tx}" y="{y-7}" font-family="DejaVu Sans,sans-serif" font-size="13" text-anchor="middle" fill="#233f55" stroke="white" stroke-width="3.5" paint-order="stroke">{escape(label)}</text>')
    out.append(f'<rect x="20" y="{H-61}" width="{W-40}" height="42" rx="6" fill="#fff6e8" stroke="#d5a75e"/><text x="{W/2}" y="{H-35}" font-family="DejaVu Sans,sans-serif" font-size="14" text-anchor="middle" fill="#68481d">{escape(note)}</text></svg>')
    Path(__file__).with_name(name+".svg").write_text("\n".join(out),encoding="utf-8")

if __name__=="__main__":
    for name,spec in SPECS.items(): draw(name,spec)

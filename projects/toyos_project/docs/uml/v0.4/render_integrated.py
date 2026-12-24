#!/usr/bin/env python3
"""Editable SVG architecture views for ToyOS v0.4; uses only Python stdlib.

The integrated view separates vertical API dependencies from long horizontal
collaboration routes; repeated names in the route lanes are the same components.
All views describe the target design, not implemented functions or a new ABI.
"""
from pathlib import Path
from xml.sax.saxutils import escape

OUT = Path(__file__).resolve().parent
INK = "#182d40"
MUTED = "#51677a"
API = "#246aab"
OWN = "#17765c"
EVENT = "#ad570b"
BOOT = "#7950a0"
REF = "#61738b"
WHITE = "#ffffff"
L5 = ("#f2eefc", "#b3a3d9")
L4 = ("#f5f1fa", "#c6b5de")
L3 = ("#edf5fc", "#a1c1df")
L2 = ("#eaf5f1", "#99c9b9")
L1 = ("#f0f3f7", "#b4c3d1")
HW = ("#f5f6f8", "#c4ccd5")
COLORS = {"api": API, "owns": OWN, "event": EVENT, "boot": BOOT, "ref": REF}
DASH = {"boot": "10 6", "ref": "6 5"}


class SVG:
    def __init__(self, w, h, title, subtitle, desc):
        self.w, self.h = w, h
        self.items = [
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img" aria-labelledby="title desc">',
            f'<title id="title">{escape(title)}</title><desc id="desc">{escape(desc)}</desc>',
            '<defs>',
        ]
        for k, c in COLORS.items():
            self.items.append(f'<marker id="{k}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6.5" markerHeight="6.5" orient="auto"><path d="M0 0 L10 5 L0 10 Z" fill="{c}"/></marker>')
        self.items.append('</defs><g font-family="DejaVu Sans, Arial, sans-serif">')
        self.rect(0, 0, w, h, "#ffffff", "none", 0)
        self.text(42, 44, title, 34, "700", INK, "start")
        self.text(42, 76, subtitle, 20, "400", MUTED, "start")

    def rect(self, x, y, w, h, fill, stroke="#c4d1db", r=10, sw=1.5):
        self.items.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

    def text(self, x, y, t, size=18, weight="400", color=INK, anchor="middle"):
        self.items.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" text-anchor="{anchor}" fill="{color}">{escape(t)}</text>')

    def arrow(self, points, kind="api", end=True, dashed=None, sw=2.6):
        d = "M " + " L ".join(f"{x} {y}" for x, y in points)
        marker = f' marker-end="url(#{kind})"' if end else ""
        pattern = DASH.get(kind) if dashed is None else ("8 6" if dashed else None)
        dash = f' stroke-dasharray="{pattern}"' if pattern else ""
        self.items.append(f'<path d="{d}" fill="none" stroke="{COLORS[kind]}" stroke-width="{sw}" stroke-linejoin="round" stroke-linecap="round"{dash}{marker}/>')

    def dot(self, x, y, kind="api"):
        self.items.append(f'<circle cx="{x}" cy="{y}" r="4.5" fill="{COLORS[kind]}"/>')

    def label(self, x, y, title, kind="api", size=15, anchor="middle"):
        self.text(x, y, title, size, "600", COLORS[kind], anchor)

    def node(self, x, y, w, h, title, lines=(), color="#6f91aa", fill=WHITE, size=19, small=16):
        self.rect(x, y, w, h, fill, color, 8, 1.5)
        linegap = 23
        yy = y + h/2 - (len(lines)*linegap)/2 + 6
        self.text(x+w/2, yy, title, size, "700")
        for i, line in enumerate(lines):
            self.text(x+w/2, yy+(i+1)*linegap, line, small, "400", MUTED)

    def band(self, x, y, w, h, title, theme, subtitle=None):
        self.rect(x, y, w, h, *theme, 13, 1.7)
        self.text(x+16, y+27, title, 20, "700", INK, "start")
        if subtitle:
            self.text(x+w-16, y+27, subtitle, 16, "400", MUTED, "end")

    def group(self, x, y, w, h, title, subtitle):
        self.rect(x, y, w, h, "#f9fdfb", "#7ab4a3", 12, 1.7)
        self.text(x+14, y+27, title, 22, "700", INK, "start")
        self.text(x+14, y+49, subtitle, 15, "400", MUTED, "start")

    def legend(self, x, y, items):
        for kind, label, span in items:
            self.arrow([(x,y),(x+44,y)], kind)
            self.text(x+56,y+5,label,16,"600",MUTED,"start")
            x += span

    def save(self, name):
        self.items.append("</g></svg>")
        (OUT/name).write_text("\n".join(self.items)+"\n", encoding="utf-8")


def integrated():
    a=SVG(2400,2370, "ToyOS v0.4 — Integrated component architecture",
          "Target design • modular monolithic kernel • five layers • component APIs and ownership made explicit",
          "Five-layer component view with boot entry, core subcomponents, hardware boundaries, and named cross-subsystem collaboration lanes.")
    a.legend(48,109,[("api","Public API / internal operation",465),("owns","Owns / manages resource",407),
                     ("event","IRQ / event flow",335),("boot","Boot / CPU boundary",370),("ref","Reference / coordination¹",438)])
    # Layer boundaries. Boot inset is deliberately outside L5 and L4.
    a.band(30,137,1720,115,"L5  USER SPACE · Ring 3",L5,"independent user address spaces")
    a.band(30,280,1720,120,"L4  ABI",L4,"trust boundary: int 0x80 / iret")
    a.band(30,442,2340,143,"L3  SERVICES",L3)
    a.text(1980,469,"policy and lifecycle",16,"400",MUTED)
    a.band(30,650,2340,535,"L2  CORE",L2,"mechanisms / resource owners · groups are peers")
    a.band(30,1240,2340,120,"L1  HAL",L1)
    a.text(1980,1267,"hardware operations only",16,"400",MUTED)
    a.band(30,1410,2340,116,"QEMU DEVICES",HW,"single x86 CPU · 32 MiB baseline RAM")

    # User request and explicit hardware transition.
    a.node(85,177,610,58,"User Shell / User Programs",("up to 8 user processes, Shell included",), "#8b79b9")
    a.node(970,177,710,58,"User Runtime",("malloc/free · printf · syscall wrappers",), "#8b79b9")
    a.arrow([(695,206),(970,206)])
    a.label(833,195,"library calls")
    a.node(85,323,610,60,"Syscall Entry / Return",("interrupt gate · frame · EAX result",), "#9c86c5")
    a.node(970,323,710,60,"Syscall Dispatcher",("ABI validation · EAX number / EBX argument VA",), "#9c86c5")
    a.arrow([(695,353),(970,353)])
    a.label(833,342,"dispatch")
    a.arrow([(1005,235),(1005,267),(345,267),(345,323)],"boot",sw=2.8)
    a.label(810,263,"int 0x80 · CPU enters Ring 0","boot")
    a.arrow([(180,323),(180,252),(180,235)],"boot",sw=2.3)
    a.label(149,272,"iret","boot")

    # Boot inset (not an extra tier and not an L4 component).
    a.rect(1770,137,600,263,"#f8f3fc","#b9a2d3",12,1.7)
    a.text(1790,164,"BOOT / INITIALIZATION BOUNDARY",20,"700",BOOT,"start")
    a.node(1792,178,174,58,"BIOS",(), "#b9a2d3",size=18)
    a.node(2010,178,337,58,"Bootloader stages 1–2",(), "#b9a2d3",size=18)
    a.arrow([(1966,207),(2010,207)],"boot")
    a.node(1792,252,555,58,"E820 · EDD · A20 · GDT",("prepare memory map + load kernel",), "#b9a2d3",size=18)
    a.arrow([(2178,236),(2178,252)],"boot")
    a.node(1792,326,555,58,"Kernel Entry",("stack / BSS / boot info handoff",), "#b9a2d3",size=18)
    a.arrow([(2070,310),(2070,326)],"boot")

    X=[50+390*i for i in range(6)]
    C=[x+180 for x in X]
    service=[
        ("File System Service",("path / FD / file operations",)),
        ("Process Service",("Loader · Reaper · spawn / wait",)),
        ("Memory Access Service",("validate · copy-in / copy-out",)),
        ("IPC Service",("handles / permissions",)),
        ("Console Service",("foreground / input / output",)),
        ("Kernel Main",("phased init · Kernel Shell",)),
    ]
    # Fanout from dispatcher. Shared line is only dispatch routing, not an event bus.
    a.arrow([(1325,383),(1325,420),(C[0],420)],end=False)
    a.arrow([(1325,420),(C[4],420)],end=False)
    for x in C[:5]:
        a.dot(x,420)
        a.arrow([(x,420),(x,492)])
    a.label(1000,412,"dispatch request by service",size=16)
    for i,(t,l) in enumerate(service):
        a.node(X[i],492,360,66,t,l,"#84a9ca",size=19)
    a.arrow([(2070,384),(2070,430),(C[5],430),(C[5],492)],"boot")
    a.label(2182,421,"one-time handoff","boot")

    # Explicit service-to-core vertical paths; labels name the contract.
    labels=["file / block operations","process lifecycle","user VA validation","message / SHM","console / keyboard"]
    for i,l in enumerate(labels):
        a.arrow([(C[i],558),(C[i],701)])
        a.rect(C[i]-165,600,330,29,"#ffffff","none",4)
        a.label(C[i],620,l,size=16)
    a.arrow([(C[5],558),(C[5],591)],"boot")
    a.rect(X[5],592,360,48,"#f8f3fc","#b9a2d3",7)
    a.text(C[5],612,"Init / debug through public APIs",15,"600",BOOT)
    a.text(C[5],630,"see boot view; no direct L1 bypass",13,"400",MUTED)

    # Inside each core group: component boxes and local named relations.
    titles=[("Storage","file metadata and physical blocks"),("Process","execution, state and CPU allocation"),("Memory","mappings and allocation"),
            ("IPC","shared communication objects"),("Interrupt / Console","asynchronous entry and input/output"),("Synchronization","common resource protection")]
    for i,(t,l) in enumerate(titles):
        a.group(X[i],701,360,466,t,l)
    def n(i, y, title, lines=(), h=59, xoff=20, w=320, size=18, theme="#69a58f", fill=WHITE):
        a.node(X[i]+xoff,y,w,h,title,lines,theme,fill,size=size,small=15)
    def v(i,y1,y2,label=None,kind="api",xoff=180):
        cx=X[i]+xoff
        a.arrow([(cx,y1),(cx,y2)],kind)
        if label: a.label(cx+9,(y1+y2)/2+5,label,kind,13,"start")
    # Storage
    n(0,765,"Directory",(),h=48,xoff=16,w=153)
    n(0,765,"Inode",(),h=48,xoff=190,w=153)
    a.arrow([(X[0]+169,789),(X[0]+190,789)])
    # Directory lookup resolves an inode through the storage API.
    n(0,849,"B+ Tree",("logical → physical block",),h=57)
    a.arrow([(X[0]+266,813),(X[0]+266,830),(C[0],830),(C[0],849)])
    n(0,944,"Block Manager",("allocate / read / write",),h=57)
    v(0,906,944,"block I/O")
    n(0,1051,"Bitmap",(),h=49,xoff=16,w=153,theme=OWN,fill="#e6f4ec")
    n(0,1051,"Cache",(),h=49,xoff=190,w=153,theme=OWN,fill="#e6f4ec")
    a.arrow([(X[0]+103,1001),(X[0]+103,1051)],"owns")
    a.arrow([(X[0]+257,1001),(X[0]+257,1051)],"owns")
    a.text(C[0],1135,"4 KiB blocks · write-through cache",15,"400",MUTED)
    # Process Core: Timer feeds Scheduler, manager/scheduling data hidden.
    n(1,765,"Timer",(),h=49)
    n(1,850,"Scheduler",("priority / RR / aging",),h=57)
    v(1,814,850,"tick","event")
    n(1,951,"PCB Manager",(),h=49,xoff=16,w=153,size=17)
    n(1,951,"Wait Queue",(),h=49,xoff=190,w=153,size=17)
    a.arrow([(X[1]+96,907),(X[1]+96,951)])
    a.arrow([(X[1]+264,907),(X[1]+264,951)])
    n(1,1052,"Context Switch",("saved frame / stack",),h=57)
    # Scheduler's context-switch call runs in left group gutter to avoid PCB/Wait Queue.
    a.arrow([(X[1]+20,880),(X[1]+8,880),(X[1]+8,1126),(C[1],1126),(C[1],1109)])
    n(1,1013,"Private PCB / FD refs",(),h=27,xoff=16,w=153,size=12,theme=OWN,fill="#e6f4ec")
    a.arrow([(X[1]+92,1000),(X[1]+92,1013)],"owns",sw=1.9)
    a.text(C[1],1153,"safe-point switch; no reverse lock call",13,"400",MUTED)
    # Memory
    n(2,765,"Paging Facade",(),h=49)
    n(2,849,"Page Table Manager",("PTM · mapping / release",),h=57)
    v(2,814,849,"map")
    n(2,948,"PD / PT Pool",(),h=48,xoff=16,w=153,theme=OWN,fill="#e6f4ec",size=16)
    n(2,948,"Metadata",(),h=48,xoff=190,w=153,theme=OWN,fill="#e6f4ec",size=16)
    a.arrow([(X[2]+100,906),(X[2]+100,948)],"owns")
    a.arrow([(X[2]+260,906),(X[2]+260,948)],"owns")
    n(2,1052,"Kernel Heap Allocator",("bounded preallocated arena",),h=57)
    a.text(C[2],1153,"separate from page mapping; no frame allocator",13,"400",MUTED)
    # IPC
    n(3,765,"IPC Object Manager",("ID / refs / lifecycle",),h=58)
    n(3,870,"Message Queue",("FIFO · send / receive",),h=57)
    n(3,985,"Shared Memory (SHM)",("attach / detach",),h=57)
    a.arrow([(C[3],823),(C[3],870)])
    a.arrow([(X[3]+20,794),(X[3]+8,794),(X[3]+8,1014),(X[3]+20,1014)])
    n(3,1081,"Queue / SHM pools",(),h=45,theme=OWN,fill="#e6f4ec")
    a.arrow([(X[3]+340,794),(X[3]+352,794),(X[3]+352,1103),(X[3]+340,1103)],"owns")
    a.text(C[3],1153,"ref-counted shared objects; IDs validated",13,"400",MUTED)
    # Interrupt and I/O (separate dispatcher and exception paths).
    n(4,765,"Interrupt / Exception Entry",("IDT · IRQ / CPU exception",),h=57,size=17)
    n(4,864,"Exception Handler",("user fault / kernel fault",),h=57)
    n(4,965,"Keyboard Queue",("IRQ producer / consumer",),h=57)
    n(4,1070,"Console / Log / Panic",("output and fatal diagnostics",),h=57)
    a.arrow([(C[4],822),(C[4],864)],"event")
    a.label(C[4]+10,849,"fault entry","event",13,"start")
    a.arrow([(X[4]+20,794),(X[4]+8,794),(X[4]+8,994),(X[4]+20,994)],"event")
    a.arrow([(X[4]+340,893),(X[4]+352,893),(X[4]+352,1098),(X[4]+340,1098)],"event")
    a.label(C[4],1055,"kernel fault","event",13)
    a.text(C[4],1153,"IRQ: no blocking or complex work",13,"400",MUTED)
    # Synchronization
    n(5,765,"Lock Manager",("acquire / try / release",),h=68)
    n(5,899,"Lock state / owners",("waiters · direct donation",),h=65,theme=OWN,fill="#e6f4ec")
    v(5,833,899,"owns","owns")
    n(5,1030,"Wait / donation mechanism",("sleep / wake via Scheduler",),h=65,theme="#aab9c4",fill="#f5f8fb",size=17)
    a.arrow([(X[5]+340,799),(X[5]+352,799),(X[5]+352,1062),(X[5]+340,1062)],"ref")
    a.text(C[5],1129,"Before Scheduler: IRQ-save / restore",15,"400",MUTED)
    a.text(C[5],1153,"No Scheduler → Lock Manager dependency",13,"600",MUTED)

    # Core-to-HAL routes. Public calls pass through group boundaries.
    a.arrow([(C[0],1167),(C[0],1290)])
    a.label(C[0]+7,1217,"sector I/O",size=15,anchor="start")
    a.arrow([(C[1],1167),(C[1],1290)])
    a.label(C[1]+8,1217,"CR3 / TSS / frame",size=15,anchor="start")
    a.arrow([(C[2],1167),(C[2],1290)])
    a.label(C[2]+8,1217,"CRx / TLB",size=15,anchor="start")
    # I/O maps to PIC/PIT/port and VGA, with one explicit junction.
    a.arrow([(C[4],1167),(C[4],1204),(C[3],1204),(C[3],1290)])
    a.arrow([(C[4],1204),(C[4],1290)])
    a.dot(C[4],1204)
    a.label(C[3]+10,1228,"EOI / timer / ports",size=15,anchor="start")
    a.label(C[4]+10,1228,"VGA / serial",size=15,anchor="start")
    a.arrow([(C[5],1167),(C[5],1290)])
    a.label(C[5]+7,1217,"IRQ-save / atomic",size=15,anchor="start")
    hal=[("ATA PIO",("read / write / flush",)),("CPU / GDT / TSS",("context / segment state",)),("CPU Control",("CR0/2/3 · TLB",)),
         ("PIC / PIT / Port I/O",("interrupt / timer / in/out",)),("VGA / Serial",("text / diagnostics",)),("IRQ / Atomics",("IF save/restore · atomic ops",))]
    for i,(t,l) in enumerate(hal): a.node(X[i],1290,360,55,t,l,"#9badbd",size=18,small=14)
    # Hardware lanes; three CPU HAL facades use the same CPU/RAM.
    for i in (0,3,4):
        a.arrow([(C[i],1345),(C[i],1460)])
    a.arrow([(C[1],1345),(C[1],1380),(C[2],1380),(C[2],1460)])
    a.arrow([(C[2],1345),(C[2],1380)],end=False)
    a.arrow([(C[5],1345),(C[5],1390),(C[2],1390),(C[2],1460)],"api")
    a.dot(C[2],1380);a.dot(C[2],1390)
    a.node(X[0],1460,360,49,"ATA disks",("boot disk ≠ 64 MiB FS disk",),"#a3afbe",size=18,small=14)
    a.node(X[1],1460,750,49,"x86 CPU / RAM",("one CPU · 32 MiB baseline",),"#a3afbe",size=18,small=14)
    a.node(X[3],1460,360,49,"PIC / PIT / Keyboard",(),"#a3afbe",size=18)
    a.node(X[4],1460,360,49,"VGA / Serial",(),"#a3afbe",size=18)
    a.rect(X[5],1460,360,49,"#faf6ff","#b9a2d3",8)
    a.text(C[5],1479,"IRQ / CPU exception entry",16,"700",BOOT)
    a.text(C[5],1497,"see CPU handoff below",14,"400",MUTED)
    # Hardware control transfer is not a software dependency; label endpoint instead of
    # a long wire crossing every layer. It is expanded in the collaboration lanes.

    # Separate route lanes = precise long-range connections, no spaghetti.
    a.rect(30,1550,2340,790,"#f7f9fc","#c3d2dd",12,1.5)
    a.text(50,1583,"Cross-subsystem collaboration",24,"700",INK,"start")
    a.text(2350,1583,"Same component names as above; lanes are selected relations, not extra instances or full call sequences.",16,"400",MUTED,"end")
    routes=[
        ("Process Service","File System Service","load executable / close file refs","api"),
        ("File System Service","PCB Manager","FD / resource reference lookup","api"),
        ("Process Service","Memory Core","address space / arena lifecycle","api"),
        ("Reaper (Process Service)","IPC Object Manager","release IPC refs after switch","api"),
        ("Process Service","Console Service","foreground handoff / restore¹","ref"),
        ("Shared Memory","Paging Facade","map / unmap shared frames","api"),
        ("Interrupt / Exception Entry","Timer → Scheduler","tick / reschedule request","event"),
        ("Exception Handler","Process Core","user fault → terminate / switch","event"),
        ("Storage / Memory / IPC","Lock Manager","protect manager-owned resources","api"),
        ("Lock Manager","Scheduler / Wait Queue","lock wait / wake / donation","api"),
        ("Message Queue","Scheduler / Wait Queue","condition wait / wake; recheck","api"),
        ("Keyboard IRQ / Queue","Scheduler / Wait Queue","IRQ-safe notification / wake request¹","event"),
        ("CPU / PIC","Interrupt / Exception Entry","IRQ or CPU exception enters IDT","boot"),
        ("Boot composition","IDT setup (L2)","register L4 syscall entry address","boot"),
        ("Scheduler / Context Switch","CPU / GDT / TSS","switch frame / CR3 / ESP0","api"),
        ("Console Service","Keyboard Queue / Console","read queue / output through public API","api"),
        ("Memory Access Service","Paging Facade","validate user page mappings","api"),
        ("Timer","PIT / PIC HAL","configure periodic timer","api"),
    ]
    def route(x,y,src,dst,label,k):
        a.rect(x,y,750,111,WHITE,"#c7d4df",9,1.2)
        a.label(x+375,y+23,label,k,16)
        a.node(x+14,y+39,315,54,src,(), "#b5c6d5",size=16)
        a.node(x+421,y+39,315,54,dst,(), "#b5c6d5",size=16)
        a.arrow([(x+329,y+66),(x+421,y+66)],k,end=k!="ref")
    for i,r in enumerate(routes): route(48+(i%3)*780,1600+(i//3)*120,*r)
    a.text(50,2325,"¹ Logical coordination or selected event flow; precise call direction / wake interface belongs to DD. Crossings without dots are independent. See companion views.",15,"400",MUTED,"start")
    a.save("11_integrated_architecture.svg")


def ownership():
    a=SVG(2050,1150,"ToyOS v0.4 — Resource ownership and references",
          "Managed state is private. A public API conveys operations; an ID or a valid reference never grants direct field access.",
          "Manager ownership of PCB, mapping state, storage, IPC and synchronization resources; opaque references, shared lifetimes and reaping.")
    a.legend(48,108,[("owns","Manager-owned state",405),("ref","ID / borrowed or retained ref",480)])
    a.text(45,157,"MANAGING COMPONENT",19,"700",MUTED,"start")
    a.text(580,157,"PRIVATE STATE / MANAGED RESOURCE",19,"700",MUTED,"start")
    a.text(1265,157,"CALLERS / REFERENCE HOLDERS",19,"700",MUTED,"start")
    rows=[
      ("PCB Manager",("PCB pool · FD slots · resource refs",),("Process Service / Scheduler", "PID or lifetime-protected opaque ref"),"PCB does not own every referenced resource."),
      ("Page Table Manager",("PD/PT pools · PDE/PTE metadata",),("Paging Facade / address-space holders", "shared PT: actual PDE references"),"PT release after mappings, references and TLB contract."),
      ("Kernel Heap Allocator",("Free lists · allocation metadata",),("Kernel components via permitted APIs", "bounded kernel arena; no direct field access"),"User Runtime allocates its own heap within its private user arena; no direct L5 → L2 call."),
      ("Block Manager",("Block bitmap · cache · block allocation",),("B+ Tree / file-system operations", "block ID; I/O through public API"),"FS metadata and file locks protect file-level consistency."),
      ("IPC Object Manager",("Message queue / SHM descriptors · pools",),("IPC Service / Reaper", "authorized ID + generation; retained refs where needed"),"Destroy pending + final reference / unmap before reclaim."),
      ("Lock Manager",("Lock owners · waiters · donation state",),("Storage / Memory / IPC", "opaque lock operations, no direct field mutation"),"Scheduler owns scheduling state; no reverse lock dependency."),
    ]
    for i,(owner,state,callers,foot) in enumerate(rows):
        y=174+i*139
        a.rect(30,y,1990,127,"#f7f9fc","#d3dce5",10,1.3)
        a.node(45,y+13,405,66,owner,(), "#82b5a1",fill="#f1faf5",size=21)
        a.node(580,y+13,560,66,state[0],(),OWN,fill="#e6f4ec",size=19)
        a.node(1265,y+13,735,66,callers[0],(callers[1],),"#a3b2c2",size=18,small=16)
        a.arrow([(450,y+46),(580,y+46)],"owns")
        a.label(515,y+34,"owns","owns",15)
        # Reference points to manager/API, not into the private resource block.
        a.arrow([(1632,y+79),(1632,y+94),(245,y+94),(245,y+79)],"ref")
        a.label(825,y+90,"reference / operation via owner","ref",14)
        a.text(48,y+119,foot,15,"400",MUTED,"start")
    a.rect(30,1020,1990,101,"#f0f6ff","#9fbada",10)
    a.text(49,1047,"Process termination coordination (L3 Reaper)",20,"700",INK,"start")
    a.text(49,1075,"Mark terminated → switch off the old stack / CR3 → release FD and IPC refs → destroy private mappings / arena / stack → release PCB.",17,"400",INK,"start")
    a.text(49,1103,"Exit record survives execution-resource release; shared resources follow their own reference and destruction conditions. Exact per-object states are deferred to DD-C18.",16,"400",MUTED,"start")
    a.save("12_resource_ownership.svg")


def boot():
    a=SVG(2050,1150,"ToyOS v0.4 — Boot and initialization architecture",
          "One-time control transfer is separate from the runtime layer DAG. Existing approved boot targets; exact address/entry contracts remain for DD.",
          "BIOS, stage 1, stage 2, kernel entry and phased Kernel Main initialization; protected mode, memory map/loaded image and initialization dependencies.")
    a.legend(48,108,[("boot","Control handoff / CPU boundary",475),("api","Public initialization operation",470),("ref","Boot data / dependency",425)])
    a.band(30,145,1990,200,"BOOTSTRAP · outside the five runtime layers",("#f8f3fc","#b9a2d3"),"Real Mode → Protected Mode")
    nodes=[(46,230,260,"BIOS",("first boot sector",)),(351,230,260,"Stage 1",("load Stage 2",)),(656,230,400,"Stage 2",("E820 · EDD · A20 · GDT",)),(1101,230,370,"Kernel Entry",("stack / BSS / boot info",)),(1516,230,485,"Kernel Main (L3)",("coordinates initialization",))]
    for x,y,w,t,lines in nodes:a.node(x,y,w,81,t,lines,"#b9a2d3",size=23,small=17)
    for (x,y,w,_,_), (nx,ny,nw,_,_) in zip(nodes,nodes[1:]):
        a.arrow([(x+w,y+40),(nx,ny+40)],"boot")
    a.label(1078,219,"PM","boot",16)
    a.rect(656,178,400,35,WHITE,"#b9a2d3",5)
    a.text(856,201,"fixed kernel area; split BIOS reads",16,"600",BOOT)
    a.rect(1101,178,370,35,WHITE,"#b9a2d3",5)
    a.text(1286,201,"boot data preserved across BSS zero",15,"600",BOOT)
    a.band(30,380,1990,148,"HANDOFF DATA",("#f0f4f8","#aebfcd"),"wire layout finalized in DD")
    a.node(50,430,620,78,"Boot information",("E820 usable/reserved map · boot disk identity","validated handoff; final wire layout in Boot DD"),"#a7bacb",size=20,small=16)
    a.node(715,430,620,78,"Loaded kernel / memory layout",("LBA 64 · load at 0x10000 (existing contract)","expanded ceiling / map bounds verified before activation"),"#a7bacb",size=20,small=16)
    a.node(1380,430,620,78,"Entry postconditions",("protected mode · valid stack · cleared BSS","interrupts not enabled into unready services"),"#a7bacb",size=20,small=16)
    a.arrow([(856,311),(856,369),(360,369),(360,430)],"ref")
    a.arrow([(856,369),(1025,369),(1025,430)],"ref")
    a.dot(856,369,"ref")
    a.arrow([(1286,311),(1286,358),(1690,358),(1690,430)],"ref")
    a.arrow([(2001,270),(2032,270),(2032,590),(2020,590)],"boot")
    a.band(30,563,1990,470,"PHASED EXPLICIT INITIALIZATION · coordinated by Kernel Main",L3,"phase-level dependencies, NOT exact execution or function signatures")
    phase=[
        ("1 · Foundation",("CPU/GDT/TSS + minimum diagnostics","IDT / exception gates","E820 / memory constraints"),"Exception handling and safe diagnostics"),
        ("2 · Memory & protection",("Paging / PTM + kernel mappings","guard / CR0.WP","Heap and reserved pools"),"Required memory and protection"),
        ("3 · Execution",("PCB / Kernel stacks / TSS state","Scheduler / Wait Queue / Locks","IRQ / PIT setup and safe enable"),"Runnable contexts and safe synchronization"),
        ("4 · Services",("ATA / File System / IPC","Syscall gate / dispatcher wiring","User Shell / foreground handoff"),"Ready services and validated user entry"),
    ]
    for i,(title,lines,foot) in enumerate(phase):
        x=47+i*496
        a.rect(x,630,464,260,WHITE,"#8eafd0",11,1.6)
        a.text(x+232,661,title,22,"700")
        for j,l in enumerate(lines): a.node(x+17,682+j*54,430,44,l,(),"#c7d6e4",size=17)
        a.text(x+232,856,foot,15,"600",MUTED)
        if i<3:a.arrow([(x+464,760),(x+496,760)],"api")
    a.rect(47,922,1948,83,"#fff7ea","#dfb76c",8)
    a.text(62,950,"Failure/activation gates",20,"700","#8a4a12","start")
    a.text(62,978,"Required initialization fails → diagnose safely and stop. FS damage → existing read-only/refuse-mount policy. Enable each IRQ / user entry only after prerequisites.",17,"400",INK,"start")
    a.text(45,1069,"Boot composition supplies L4 syscall entry to L2 IDT setup; it is not permission for ordinary L2 → L4 calls.",18,"600",BOOT,"start")
    a.text(45,1102,"Boot image and separate FS disk remain distinct. BootLoader DD will finalize EDD chunking, E820 buffer placement, error paths, and load-size/Linker contracts.",17,"400",MUTED,"start")
    a.save("13_boot_initialization_architecture.svg")


if __name__ == "__main__":
    integrated()
    ownership()
    boot()

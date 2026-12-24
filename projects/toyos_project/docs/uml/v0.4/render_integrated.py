#!/usr/bin/env python3
"""Render the selected whole-system interaction view. No external dependencies."""
from pathlib import Path
from xml.sax.saxutils import escape

W, H = 1750, 1490
s = []
def add(x):
    s.append(x)
def rect(x,y,w,h,fill,stroke='#d0dce2',r=12,sw=1.5):
    add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')
def txt(x,y,t,sz=17,weight='400',color='#203748',align='middle'):
    add(f'<text x="{x}" y="{y}" fill="{color}" font-size="{sz}" font-weight="{weight}" text-anchor="{align}">{escape(t)}</text>')
def band(y,h,title,fill,stroke,width=1655,tx=60):
    rect(35,y,width,h,fill,stroke,16,1.6)
    txt(tx,y+30,title,18,'700',align='start')
def node(x,y,w,h,title,lines=(),stroke='#66879d',fill='white'):
    rect(x,y,w,h,fill,stroke,10,1.6)
    n=1+len(lines)
    yy=y+(h-(n-1)*21)/2+6
    txt(x+w/2,yy,title,18,'700')
    for i,line in enumerate(lines):
        txt(x+w/2,yy+(i+1)*21,line,15,color='#40596b')
COL={'api':'#286b9c','resource':'#25816a','event':'#aa6a1f','init':'#aa6a1f'}
def path(points,kind='api',end=True,dash=False):
    d='M '+' L '.join(f'{x} {y}' for x,y in points)
    marker=f' marker-end="url(#{kind})"' if end else ''
    pattern=' stroke-dasharray="8 6"' if dash else ''
    add(f'<path d="{d}" fill="none" stroke="{COL[kind]}" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round"{marker}{pattern}/>')
def chip(x,y,label,kind='resource'):
    add(f'<circle cx="{x}" cy="{y}" r="12" fill="white" stroke="{COL[kind]}" stroke-width="2"/>')
    txt(x,y+4.5,label,13,'700',COL[kind])
def edge_label(x,y,label,kind='api'):
    txt(x,y,label,14,'500',COL[kind])
def junction(x,y,kind):
    add(f'<circle cx="{x}" cy="{y}" r="3.8" fill="{COL[kind]}"/>')

add(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" aria-labelledby="title desc">')
add('<title id="title">ToyOS v0.4 — Integrated system architecture</title><desc id="desc">Five layers, bootstrap and virtual hardware, plus the core service and resource collaboration paths. Numbered arrows are explained in the key below.</desc>')
add('<defs>')
for kind,col in COL.items():
    add(f'<marker id="{kind}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="{col}"/></marker>')
add('</defs><g font-family="DejaVu Sans, Arial, sans-serif">')
rect(0,0,W,H,'white','none',0)
txt(875,34,'ToyOS v0.4 — Integrated system architecture',28,'700')
txt(875,61,'Target design · selected cross-subsystem interactions, not an exhaustive call graph',16,color='#526879')

# Layer boundaries
band(80,110,'L5  USER SPACE · Ring 3','#f0f2fc','#8b9ad2')
band(215,110,'L4  SYSTEM CALL · Ring 3 → Ring 0','#f5f0fc','#b39bd3',width=1360)
band(350,165,'L3  KERNEL SERVICES · policy and lifecycle','#edf5fc','#86aaca')
band(650,300,'L2 KERNEL CORE','#eef8f5','#81b8aa',tx=1445)
band(986,120,'L1 Hardware abstraction','#f2f5f7','#a1b0ba',tx=350)
band(1145,108,'QEMU hardware · 1 CPU / 32 MiB baseline','#f1f4f6','#a1b0ba',tx=330)

# Common incoming request / response flow and dispatcher fanout
path([(875,167),(875,252)])
edge_label(1006,207,'int 0x80 · return by iret')
path([(875,303),(875,385),(180,385)],end=False)
path([(875,385),(1290,385)],end=False)
for x in (180,455,730,1005,1290):
    path([(x,385),(x,408)])
for x in (180,455,730,1005,1290,875):
    junction(x,385,'api')
edge_label(1025,373,'dispatch by request type')

# Vertical service-to-core API paths
for x in (180,455,730,1005,1290):
    path([(x,489),(x,689)])
# Boot handoff and init/debug, separate from dispatch.
path([(1560,300),(1560,408)],'init',dash=True)
path([(1560,489),(1560,539),(1370,539),(1370,689)])
edge_label(1495,531,'init / debug')

# Cross-service and cross-core resource coordination (numbered)
path([(330,445),(305,445)],'resource')
chip(317,425,'1')
path([(270,489),(270,550),(370,550),(370,689)],'resource')
chip(319,550,'2')
path([(545,489),(545,566),(650,566),(650,689)],'resource')
chip(595,566,'3')
path([(568,489),(568,607),(930,607),(930,689)],'resource')
chip(804,607,'4')
path([(880,751),(855,751)],'resource')
chip(868,729,'5')

# Interrupt handler -> scheduler and resource lock relations
path([(1340,814),(1340,834),(530,834),(530,814)],'event')
chip(1150,834,'6','event')
# Three resource owners use the common blocking lock manager.
path([(260,814),(260,863),(1525,863),(1525,814)],'resource')
path([(700,814),(700,863)],'resource',end=False)
path([(965,814),(965,863)],'resource',end=False)
junction(700,863,'resource');junction(965,863,'resource')
chip(1165,863,'7')
# Message receive/send condition waits are distinct from lock acquisition waits.
path([(1085,814),(1085,884),(565,884),(565,814)],'resource')
chip(880,884,'9')
# No reverse scheduler -> Lock Manager dependency
path([(1635,814),(1635,907),(405,907),(405,814)],'resource')
chip(1130,907,'8')

# Core -> HAL. Orthogonal routes pass over other links without junctions.
path([(105,814),(105,1015),(175,1015),(175,1031)])
path([(345,814),(345,945),(620,945),(620,1031)])
path([(838,814),(838,1031)])
path([(1660,814),(1660,965),(900,965),(900,1031)],'resource')
path([(1390,814),(1390,1031)])
edge_label(185,975,'sector I/O')
edge_label(500,937,'CPU context')
edge_label(780,980,'CR3 / TLB')
edge_label(1210,980,'IRQ-save / atomic','resource')
edge_label(1437,982,'EOI / I/O')

# HAL -> devices
path([(190,1084),(190,1183)])
path([(765,1084),(765,1183)])
path([(1305,1084),(1305,1183)])
# A conceptual hardware event path outside layer boxes; not a public API.
path([(765,1232),(765,1240),(1720,1240),(1720,1210)],'init',end=False,dash=True)
path([(1595,1210),(1720,1210)],'init',end=False,dash=True)
junction(1720,1210,'init')
path([(1720,1210),(1720,629),(1380,629),(1380,689)],'init',dash=True)
edge_label(1595,621,'IRQ / CPU exception entry','init')

# Boxes are painted after edges so routes never obscure node text.
node(560,119,630,48,'User Shell · User Programs · User Runtime')
node(560,252,630,51,'Entry / Dispatcher / Return',('ABI: EAX syscall/result · EBX argument pointer',))
node(1440,229,240,71,'Boot boundary',('BIOS / stages 1–2','E820 · A20 · EDD'),stroke='#c69446',fill='#fff4dd')

xs=[55,330,605,880,1155,1430]
titles=['File System Service','Process Service','Memory Access','IPC Service','Console Service','Kernel Main']
subs=[('Paths / file ops / FD',),('Loader / Reaper',),('copy-in / copy-out',),('Handles / permissions',),('Foreground / input',),('Kernel Shell / init',)]
for x,t,l in zip(xs,titles,subs):
    node(x,408,250,81,t,l)

titles=['Storage Core','Process Core','Memory Core','IPC Core','Interrupt / Console','Synchronization']
subs=[('Inode / Directory / B+ Tree','Block Manager / Cache','Bitmap / allocation'),
      ('PCB / resource refs','Scheduler / Wait Queue','Context Switch'),
      ('Paging Facade / PTM','PD / PT Pool','Heap / arena'),
      ('IPC Object Manager','Message Queue','Shared Memory (SHM)'),
      ('IDT / IRQ / fault / PIT','Keyboard Queue','Console / log / panic'),
      ('Lock Manager','Blocking locks','Priority inheritance')]
for x,t,l in zip(xs,titles,subs):
    node(x,689,250,125,t,l,stroke='#69a291',fill='#ffffff' if t!='Synchronization' else '#dff2e6')
# Labels on local service-to-core arrows lie in the empty gap before L2.
for x,l in [(180,'file / block operations'),(455,'spawn / wait / reap'),(730,'validate pages'),(1005,'message / SHM'),(1290,'console / input')]:
    rect(x-90,506,180,27,'white','none',4)
    edge_label(x,525,l)
node(70,1031,240,53,'ATA PIO',('read / write / flush',))
node(575,1031,380,53,'CPU / TSS / GDT',('CRx / IRQ / atomics',))
node(1155,1031,300,53,'PIC / PIT / Port I/O',('VGA / Serial',))
node(70,1183,240,49,'ATA disks',('Boot + separate FS image',))
node(575,1183,380,49,'x86 CPU / RAM')
node(1015,1183,580,49,'PIC / PIT / keyboard · VGA / Serial')

# Color key and numbered cross-subsystem edge key
rect(35,1275,1655,195,'#fbfcfd','#c8d5db',12)
txt(55,1302,'How to read the arrows',18,'700',align='start')
for x,kind,label,dashed in [(58,'api','Request / public API',False),(440,'resource','Resource / synchronization',False),(885,'event','IRQ-handler control',False),(1245,'init','Hardware / boot entry',True)]:
    path([(x,1323),(x+44,1323)],kind,dash=dashed)
    txt(x+55,1328,label,14,'500',align='start')
for row,items in enumerate([
    [('1','Loader → FS: read program binary'),('2','FS → Process: FD lookup'),('3','Process → Memory: address space'),('4','Reaper → IPC: release references')],
    [('5','IPC → Memory: shared-page map'),('6','IRQ/fault → Scheduler: tick/terminate'),('7','Storage / Memory / IPC → locks'),('8','Lock → Scheduler: sleep/wake/donation')]
]):
    yy=1362+row*34
    for col,(n,label) in enumerate(items):
        xx=60+col*407
        chip(xx+10,yy-4,n,'event' if n=='6' else 'resource')
        txt(xx+29,yy,label,13,'500',align='start')
chip(70,1426,'9')
txt(89,1430,'Message Queue → Scheduler: condition wait / wakeup',13,'500',align='start')
txt(55,1457,'Crossing lines without a filled junction are independent; arrows summarize logical cooperation, not fixed function signatures or an execution sequence.',13,color='#536a78',align='start')
add('</g></svg>')
Path(__file__).with_name('11_integrated_architecture.svg').write_text('\n'.join(s)+'\n',encoding='utf-8')

#!/usr/bin/env python3
"""Editable SVGs for the Bootloader DD; Korean labels and shared relation legend.
Standard library only. Run from any directory. No implementation behavior is implied.
"""
from pathlib import Path
from xml.sax.saxutils import escape

OUT = Path(__file__).resolve().parent
FONT = "'Noto Sans CJK KR','Malgun Gothic',sans-serif"
INK, MUTED, BORDER, PAPER = "#18334b", "#526675", "#c4d1dc", "#ffffff"
CONTROL, DEP, DATA, FAIL = "#7546a3", "#2368a1", "#267750", "#b94b48"
BLUE, PURPLE, GREEN, GOLD, RED = "#edf5fd", "#f3edf9", "#e9f5ee", "#fff5df", "#fceeed"
GRAY = "#f3f6f9"

class SVG:
    def __init__(self, w,h,title,subtitle):
        self.w,self.h=w,h
        self.a=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img">',
                f'<title>{escape(title)}</title><desc>{escape(subtitle)}</desc>',
                '<defs>']
        for name,color in [('control',CONTROL),('dep',DEP),('data',DATA),('fail',FAIL),('return',MUTED)]:
            self.a.append(f'<marker id="{name}" markerWidth="9" markerHeight="8" refX="8" refY="4" orient="auto"><path d="M0 0 L8 4 L0 8" fill="{"none" if name in ("dep","return") else color}" stroke="{color}" stroke-width="1.2"/></marker>')
        self.a+=['</defs>',f'<rect width="{w}" height="{h}" fill="{PAPER}"/>']
        self.text(36,46,title,30,bold=True)
        self.text(36,82,subtitle,17,color=MUTED)
    def text(self,x,y,t,size=17,bold=False,color=INK,anchor="start"):
        self.a.append(f'<text x="{x}" y="{y}" font-family="{FONT}" font-size="{size}" font-weight="{"700" if bold else "400"}" text-anchor="{anchor}" fill="{color}">{escape(str(t))}</text>')
    def lines(self,x,y,ls,size=16,spacing=25,color=MUTED,anchor="start"):
        for i,l in enumerate(ls): self.text(x,y+i*spacing,l,size,color=color,anchor=anchor)
    def rect(self,x,y,w,h,fill=PAPER,stroke=BORDER,rx=10):
        self.a.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>')
    def panel(self,x,y,w,h,title,sub=""):
        self.rect(x,y,w,h,"#f8fafc",BORDER,12)
        self.text(x+18,y+30,title,21,bold=True)
        if sub:self.text(x+18,y+55,sub,15,color=MUTED)
    def box(self,x,y,w,h,title,lines=(),fill=BLUE,stroke=BORDER,size=18,subsize=15,center=False):
        self.rect(x,y,w,h,fill,stroke,8)
        tx=x+w/2 if center else x+14; anc="middle" if center else "start"
        self.text(tx,y+29,title,size,bold=True,anchor=anc)
        self.lines(tx,y+54,lines,subsize,23,anchor=anc)
    def arrow(self,pts,kind="control",label=None,lx=None,ly=None,anchor="middle"):
        colors={"control":CONTROL,"dep":DEP,"data":DATA,"fail":FAIL,"return":MUTED}
        dash={"dep":"7 5","data":"2 5","return":"6 4"}.get(kind)
        d="M"+" L".join(f"{x} {y}" for x,y in pts)
        self.a.append(f'<path d="{d}" fill="none" stroke="{colors[kind]}" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" {"stroke-dasharray="+chr(34)+dash+chr(34) if dash else ""} marker-end="url(#{kind})"/>')
        if label is not None:
            # White stroke makes labels legible over crossing guides, not a colored-only distinction.
            self.a.append(f'<text x="{lx}" y="{ly}" font-family="{FONT}" font-size="14" font-weight="600" text-anchor="{anchor}" fill="{colors[kind]}" stroke="white" stroke-width="4" paint-order="stroke">{escape(label)}</text>')
    def line(self,x1,y1,x2,y2,stroke=BORDER,dash=None,width=1.2):
        self.a.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{stroke}" stroke-width="{width}"'+(f' stroke-dasharray="{dash}"' if dash else '')+'/>')
    def diamond(self,cx,cy,w,h,text):
        self.a.append(f'<polygon points="{cx},{cy-h/2} {cx+w/2},{cy} {cx},{cy+h/2} {cx-w/2},{cy}" fill="{GOLD}" stroke="#c5a76a" stroke-width="1.5"/>')
        self.text(cx,cy+5,text,16,bold=True,anchor="middle")
    def note(self,x,y,w,h,lines,fill=GOLD):
        self.rect(x,y,w,h,fill,"#d9c99f" if fill==GOLD else BORDER,8)
        self.lines(x+14,y+25,lines,15,24,INK)
    def legend(self,items,y=112):
        x=36
        for kind,label,width in items:
            self.arrow([(x,y),(x+48,y)],kind)
            self.text(x+58,y+5,label,15,color=MUTED)
            x+=width
    def save(self,name):
        (OUT/(name+".svg")).write_text("\n".join(self.a+["</svg>"])+"\n",encoding="utf-8")

def components():
    a=SVG(1580,1090,"Bootloader 구성요소와 의존 관계","제어권 전달, 서비스 호출 의존, 데이터 전달을 구분한다. Bootloader는 커널 런타임 계층 밖에서 한 번 실행된다.")
    a.legend([("control","제어권 전달 (jump/call)",330),("dep","호출자 → 필요한 서비스/기능",390),("data","데이터 작성·전달",310),("fail","실패 시 중단",230)])
    a.panel(30,145,1520,220,"1  부팅 경로 — 누가 다음 단계의 실행을 시작하는가?")
    boxes=[(50,235,"BIOS (펌웨어)",["첫 부트 섹터 적재","부팅 디스크 번호 전달"]),
           (353,235,"Stage 1",["초기 레지스터·스택","Stage 2와 헤더 읽기"]),
           (656,235,"Stage 2",["메모리·커널 검증","32비트 실행 환경 준비"]),
           (959,235,"Kernel Entry",["데이터 레지스터 초기화","BSS 초기화·정보 인계"]),
           (1262,235,"Kernel Main",["BootInfo 검증·복사","커널 초기화 시작"])]
    for x,y,t,l in boxes:a.box(x,y,248,105,t,l,GREEN if t=="Kernel Main" else PURPLE,center=True)
    for i,l in enumerate(["0x7C00","0x7E00","0x10000","C 함수"]):
        x=boxes[i][0]+248; nx=boxes[i+1][0]
        a.arrow([(x,288),(nx,288)],"control",l,(x+nx)/2,275)
    a.text(807,220,"Real Mode에서 검증 후 → Protected Mode",14,color=CONTROL,anchor="middle")
    a.panel(30,385,570,515,"2  BIOS 서비스 의존","점선 화살표는 서비스를 요청하는 쪽에서 제공자 방향.")
    a.box(50,470,237,86,"Stage 1 / EDD 검사",["지원 확인 및 Stage 2 적재"],BLUE,center=True)
    a.box(317,470,263,86,"Stage 2 / 디스크 읽기",["커널을 분할 적재"],BLUE,center=True)
    a.box(96,620,440,100,"BIOS 디스크 서비스",["디스크 섹터 읽기 (EDD)","INT 13h: AH=41h 지원 확인, AH=42h 읽기"],GRAY,center=True)
    a.arrow([(168,556),(168,585),(206,585),(206,620)],"dep")
    a.arrow([(449,556),(449,585),(426,585),(426,620)],"dep")
    a.box(50,770,237,92,"Stage 2 / E820 수집",["사용 가능 RAM·예약 영역"],BLUE,center=True)
    a.box(329,770,251,92,"BIOS 메모리 서비스",["INT 15h, EAX=E820h"],GRAY,center=True)
    a.arrow([(287,816),(329,816)],"dep")
    a.panel(620,385,930,515,"3  Stage 2 내부 기능과 BootInfo 인계","내부 보조 기능은 Stage 2가 필요할 때 호출한다. 이 그림은 호출 순서가 아니다.")
    a.box(642,468,260,84,"Stage 2 조정자",["검증 성공 후 다음 단계"],PURPLE,center=True)
    funcs=[(642,635,"메모리 맵 수집·검증",["E820 / 예약 영역 검사"]),
           (940,635,"디스크 읽기·헤더 검사",["EDD / 크기 / 분할 적재"]),
           (1238,635,"커널 CRC32 검사",["실제 바이너리 전체 검증"]),
           (940,773,"A20·모드 전환",["주소 중첩 검사 / GDT / PM"]),
           (1238,773,"부팅 오류 처리",["VGA 메시지 / 안전 정지"])]
    for x,y,t,ls in funcs:a.box(x,y,286,82,t,ls,RED if "오류" in t else BLUE,center=True)
    a.arrow([(772,552),(772,613),(785,613),(785,635)],"dep")
    a.arrow([(902,505),(1083,505),(1083,635)],"dep")
    a.arrow([(902,525),(1381,525),(1381,635)],"dep")
    a.arrow([(902,540),(934,540),(934,746),(1083,746),(1083,773)],"dep")
    a.arrow([(902,550),(1232,550),(1232,749),(1381,749),(1381,773)],"fail","실패 시",1310,737)
    a.box(642,773,286,82,"BootInfo (0x5000)",["E820 정보·부팅 디스크 번호"],GREEN,center=True)
    a.arrow([(785,717),(785,773)],"data","작성",813,747,"start")
    a.panel(30,920,1520,136,"4  BootInfo의 데이터 소유권 — 작성부터 반환까지")
    a.box(50,975,375,58,"Stage 2 작성 → 원본 4 KiB 예약",(),GREEN,size=16,center=True)
    a.box(602,975,375,58,"Kernel Entry: 포인터 전달",(),BLUE,size=16,center=True)
    a.box(1154,975,375,58,"Kernel Main: 검증 후 내부 복사",(),GREEN,size=16,center=True)
    a.arrow([(425,1004),(602,1004)],"data","원본 참조",514,992)
    a.arrow([(977,1004),(1154,1004)],"data","읽기·복사",1065,992)
    a.save("14_boot_components")

def sequence():
    a=SVG(1580,1430,"부팅 Sequence Diagram — 누가 누구에게 무엇을 요청하는가","위에서 아래로 시간 순서. 파란 점선은 BIOS 요청, 회색 점선은 응답, 보라색은 다음 실행 단계 인계.")
    a.legend([("dep","BIOS 서비스 요청",310),("return","결과 반환",260),("control","실행 위치 변경 / 호출 (BootInfo 포인터 포함)",610)])
    xs=[160,475,790,1105,1420]
    for x,t,d in zip(xs,["BIOS","Stage 1","Stage 2","Kernel Entry","Kernel Main"],["펌웨어","작은 초기 로더","핵심 로더","C 실행 준비","운영체제 초기화"]):
        a.box(x-130,155,260,78,t,[d],PURPLE if t!="Kernel Main" else GREEN,center=True)
        a.line(x,233,x,1302,dash="5 5")
    def msg(i,j,y,l,k):a.arrow([(xs[i],y),(xs[j],y)],k,l,(xs[i]+xs[j])/2,y-8)
    def selfbox(i,y,title,ls=()):
        a.box(xs[i]-137,y,274,70 if ls else 48,title,ls,BLUE,center=True,size=15,subsize=13)
    def phase(y,t):a.rect(26,y,1528,26,GRAY,BORDER,3);a.text(40,y+18,t,15,bold=True)
    phase(251,"① 첫 섹터 실행 및 Stage 2 적재")
    msg(0,1,306,"첫 섹터 0x7C00 실행 / 부팅 디스크 DL","control")
    msg(1,0,350,"EDD 지원 확인 (INT 13h / AH=41h)","dep")
    msg(0,1,390,"EDD 지원 확인 (정상 경로)","return")
    msg(1,0,436,"LBA 1–63 읽기 (EDD)","dep")
    msg(0,1,476,"Stage 2 + 헤더 적재 성공","return")
    msg(1,2,522,"0x7E00으로 jump","control")
    phase(545,"② Stage 2: 사용 가능한 메모리 확인 → 이미지 적재 및 검증")
    msg(2,0,595,"메모리 맵 요청 반복 (INT 15h / E820)","dep")
    msg(0,2,635,"20/24B 메모리 Entry + 다음 호출 값","return")
    selfbox(2,653,"BootInfo 작성 / 범위·헤더 검사")
    msg(2,0,738,"LBA 64–575: 64섹터씩 8개 블록","dep")
    msg(0,2,778,"블록 읽기 성공 (실패 경로는 Activity 15)","return")
    selfbox(2,799,"전체 CRC32 계산·비교")
    selfbox(2,858,"A20 활성화 및 주소 중첩 검사")
    phase(925,"③ 32비트 실행 환경으로 전환하고 커널에 제어권 인계")
    selfbox(2,965,"GDT / Protected Mode / SS·ESP")
    msg(2,3,1043,"0x10000 jump; 인터럽트 차단","control")
    selfbox(3,1060,"나머지 레지스터 및 BSS 초기화")
    msg(3,4,1139,"kernel_main(BootInfo*)","control")
    selfbox(4,1157,"BootInfo 검증 및 커널 내부 복사")
    selfbox(4,1220,"GDT/TSS·IDT 등 후속 초기화")
    a.note(30,1328,1520,70,["읽기·범위·CRC·A20 등 필수 검사가 실패하면 후속 단계로 진행하지 않는다. 분기와 재시도는 Activity Diagram(15) 참조.",
                                "이후 Paging, Scheduler, 서비스 초기화 및 Ring 3 실행 경로는 초기화 구조도(13)와 AD에서 이어진다."])
    a.save("05_sequence_boot")

def activity():
    a=SVG(1420,1690,"부팅 Activity Diagram — 검증 관문과 실패 처리","중앙은 정상 진행, 왼쪽은 디스크 재시도, 오른쪽은 공통 오류 중단. 마름모는 조건에 따른 분기.")
    a.legend([("control","정상 진행 / 예·아니오",340),("fail","필수 검사 실패 → 중단",350)])
    cx=625; w=530
    def task(y,t,ls=(),fill=BLUE,h=66):
        a.box(cx-w/2,y,w,h,t,ls,fill,center=True,size=17,subsize=14)
    task(150,"BIOS / Stage 1",["초기 실행 환경 설정·EDD 확인·Stage 2 적재"])
    a.arrow([(cx,216),(cx,230)],"control"); a.diamond(cx,260,390,56,"지원 및 Stage 2 적재 성공?")
    a.arrow([(cx,288),(cx,306)],"control","예",658,301,"start")
    task(306,"Stage 2: E820 수집 및 BootInfo 작성",["사용 가능한 메모리 범위와 이미지 헤더 검사"])
    a.arrow([(cx,372),(cx,388)],"control");a.diamond(cx,417,390,56,"메모리·헤더 유효?")
    a.arrow([(cx,445),(cx,463)],"control","예",657,459,"start")
    task(463,"현재 커널 블록 읽기",["32 KiB / 64 sectors · 같은 LBA와 목적지 유지"])
    a.arrow([(cx,529),(cx,545)],"control");a.diamond(cx,575,390,56,"읽기 성공?")
    a.arrow([(cx,603),(cx,618)],"control","예",655,615,"start")
    task(618,"다음 블록으로 주소 갱신",["LBA·물리 주소·남은 섹터 수 변경"],GREEN)
    a.arrow([(cx,684),(cx,701)],"control");a.diamond(cx,730,390,56,"남은 블록 있음?")
    a.arrow([(cx,758),(cx,777)],"control","아니오",661,772,"start")
    task(777,"커널 실제 길이만 전체 CRC32 계산",["적재 완료 후 Real Mode에서 한 번 순회"])
    a.arrow([(cx,843),(cx,859)],"control");a.diamond(cx,889,390,56,"빌드 시 CRC32와 일치?")
    a.arrow([(cx,917),(cx,936)],"control","예",659,932,"start")
    task(936,"Fast A20 활성화 및 검증",["1 MiB 차이 주소의 중첩 여부 확인 · 검사값 복원"])
    a.arrow([(cx,1002),(cx,1018)],"control");a.diamond(cx,1048,390,56,"A20 정상?")
    a.arrow([(cx,1076),(cx,1094)],"control","예",657,1090,"start")
    task(1094,"GDT / Protected Mode / 스택",["32비트 코드 진입, SS/ESP 설정, 인터럽트 차단"],PURPLE)
    a.arrow([(cx,1160),(cx,1180)],"control")
    task(1180,"Kernel Entry",["레지스터 및 BSS 초기화 · BootInfo 포인터 전달"],PURPLE)
    a.arrow([(cx,1246),(cx,1266)],"control")
    task(1266,"Kernel Main: BootInfo 검증",["유효한 경우 내부 복사 및 소유권 이전"],GREEN)
    a.arrow([(cx,1332),(cx,1345)],"control")
    a.diamond(cx,1375,390,56,"BootInfo 유효?")
    a.arrow([(cx,1403),(cx,1420)],"control","예",658,1416,"start")
    task(1420,"커널 자체 초기화 시작",["이후 초기화 순서는 구조도(13) 참조"],GREEN)
    a.arrow([(820,1375),(1160,1375)],"fail","아니오",955,1363)
    a.box(1160,1340,230,75,"커널 측 오류 처리",["검증 오류 진단 · 안전 정지"],RED,FAIL,16,14,True)
    # retry branch and next-block loop, labels at clear horizontal segments
    a.diamond(161,575,260,56,"시도 횟수 < 5?")
    a.arrow([(430,575),(291,575)],"control","아니오",358,562)
    a.arrow([(161,547),(161,496),(360,496)],"control","예: 같은 블록",255,484)
    a.arrow([(430,730),(325,730),(325,514),(360,514)],"control","예: 다음 블록",375,717)
    # Failure bus to common action, red = stop. Each line is explicitly labelled.
    for yy in (260,417,889,1048):
        a.arrow([(820,yy),(1130,yy),(1130,1160),(1160,1160)],"fail","아니오",932,yy-9)
    a.arrow([(161,603),(161,645)],"fail","아니오",210,629)
    a.box(34,645,254,70,"5회 실패 → 공통 중단",["오류 출력 후 CPU 정지"],RED,FAIL,15,14,True)
    a.box(1160,1135,230,132,"공통 실패 처리",["원인별 VGA 오류","인터럽트 차단","CPU 정지 반복"],RED,FAIL,16,14,True)
    a.note(30,1540,1360,103,["읽기 실패만 재시도한다. 각 블록은 최초 시도 포함 최대 5회; BIOS 디스크 리셋 없음.",
                                "메모리 확인·헤더·CRC32·A20 실패 시 재적재하거나 다음 단계로 진행하지 않는다.",
                                "Kernel의 BootInfo 검증 실패 역시 커널 측 안전 진단 및 중단으로 이어진다."])
    a.save("15_boot_activity")

def memory():
    a=SVG(1420,1040,"디스크 이미지와 물리 메모리 배치","왼쪽은 디스크에 저장하는 순서, 오른쪽은 RAM에 놓이는 실제 주소. 주소 구간은 [시작, 끝)이며 그림은 실제 크기 비율이 아니다.")
    a.legend([("control","디스크 → RAM 적재",330)])
    a.panel(30,150,490,680,"부팅 디스크 (288 KiB)","1 섹터 = 512 B · 총 576 섹터")
    a.panel(770,150,620,820,"물리 메모리 (RAM / MMIO)","낮은 주소부터 높은 주소 순서. 생략된 구간 존재.")
    # ascending rows, fixed positions expose matching addresses
    rows=[("IVT / BIOS 데이터","0x0000–0x0500",GRAY),("BootInfo 4 KiB","0x5000–0x6000",GREEN),
          ("A20 검사·초기 스택","0x6000–0x7C00",GRAY),("Stage 1 (512 B)","0x7C00–0x7E00",PURPLE),
          ("Stage 2 / 임시 GDT","0x7E00–0xFA00",PURPLE),("Kernel Header","0xFA00–0xFC00",GOLD),
          ("Kernel raw + 패딩 (256 KiB)","0x10000–0x50000",BLUE),("초기 BSS·정적 영역","파일 끝–0x8B000",GRAY),
          ("Guard 4 KiB / 초기 스택 16 KiB","0x8B000–0x8C000 / 0x8C000–0x90000",RED),("VGA 하드웨어 메모리","0xB8000–0xB9000",GRAY),
          ("Paging·Heap 등 런타임 영역","0x100000 이상",GREEN)]
    for i,(t,addr,fill) in enumerate(rows):
        y=226+i*65
        a.rect(792,y,576,56,fill,BORDER,5);a.text(807,y+23,t,17,bold=True);a.text(807,y+45,addr,15,color=MUTED)
    blocks=[(421,"LBA 0   Stage 1","512 B",PURPLE,3,"BIOS가 읽음"),
            (486,"LBA 1–62   Stage 2","31 KiB max",PURPLE,4,"Stage 1 적재"),
            (551,"LBA 63   검증용 헤더","512 B (12 B 데이터)",GOLD,5,"Stage 1 함께 적재"),
            (616,"LBA 64–575   커널","256 KiB 고정 (raw + 0 패딩)",BLUE,6,"Stage 2, 8 × 64 섹터")]
    for y,t,sub,fill,i,l in blocks:
        a.box(52,y,446,56,t,(),fill,size=17)
        a.text(66,y+47,sub,14,color=MUTED)
        py=226+i*65+28
        a.arrow([(498,y+28),(792,py)],"control",l,645,py-9)
    a.note(52,245,446,118,["BootInfo는 디스크에 저장하지 않는다.","Stage 2가 BIOS 메모리 정보를 수집하여","RAM 0x5000에 생성한다."])
    a.note(52,713,446,98,["CRC32는 Header의 실제 길이만 검증한다.","BSS와 패딩은 대상에서 제외한다.","BSS 초기화는 Kernel Entry 책임."])
    a.note(30,870,690,94,["주소 예약 ≠ 실제 RAM 할당 또는 접근 차단.","Guard는 부팅 중 예약하고 Paging 이후 미매핑 처리.","GDT·BootInfo의 생명주기는 DD §3·4 참조."])
    a.save("16_boot_memory")

def data():
    a=SVG(1510,1130,"Bootloader 자료구조 — 누가 작성하고 누가 읽는가","숫자 옆 +값은 구조체 시작 주소로부터의 바이트 오프셋. 필드 배치는 C/NASM에서 동일해야 한다.")
    a.legend([("data","데이터 구성 / 복사",340)])
    def table(x,y,w,title,sub,rows,fill):
        h=90+len(rows)*36
        a.rect(x,y,w,h,fill,BORDER,9)
        a.text(x+16,y+28,title,21,bold=True)
        a.text(x+16,y+54,sub,15,color=MUTED)
        a.line(x+12,y+68,x+w-12,y+68)
        for i,(off,name,size) in enumerate(rows):
            yy=y+94+i*36
            a.text(x+18,yy,off,15,color=MUTED)
            a.text(x+86,yy,name,16,bold=False)
            a.text(x+w-20,yy,size,15,anchor="end",color=MUTED)
            if i+1<len(rows):a.line(x+12,yy+11,x+w-12,yy+11)
        return h
    a.panel(30,148,1450,490,"1  BootInfo — Stage 2가 작성하고 Kernel이 읽는 부팅 정보","메모리 0x5000부터 예약된 4 KiB. 생성 후 읽기 전용 계약; 커널 복사 완료 뒤 예약 해제 가능.")
    table(50,228,558,"BootInfo V1 (3,084 B)","상위 12 B + 최대 128개 메모리 Entry",
          [("+0","Magic (식별값)","4 B"),("+4","Version (버전)","2 B"),("+6","Entry Count (실제 개수)","2 B"),("+8","Boot Drive (부팅 디스크)","1 B"),("+9","Reserved (정렬/예약)","3 B"),("+12","E820 Entry[128]","3,072 B")],GREEN)
    table(827,228,633,"E820 Entry (24 B)","BIOS 원본 20 B 또는 24 B → 공통 24 B",
          [("+0","Base (시작 주소)","8 B"),("+8","Length (영역 크기)","8 B"),("+16","Type (가용/예약 등)","4 B"),("+20","Attributes (확장 속성)","4 B")],BLUE)
    a.arrow([(608,228+94+5*36-6),(735,228+94+5*36-6),(735,340),(827,340)],"data","1..128개 유효 항목",720,460)
    a.note(827,478,633,84,["20 B 반환: Attributes=1 기본값으로 보완.",
                             "24 B 반환: BIOS가 반환한 확장 속성 유지."])
    a.text(50,607,"Kernel Main: Magic/Version/Entry Count 검증 → 내부 복사 → 원본 참조 종료",17,bold=True,color=DATA)
    a.panel(30,660,1450,435,"2  이미지 헤더와 디스크 요청 패킷 — 역할이 다른 두 자료구조")
    table(50,740,650,"Kernel Header (LBA 63 / 0xFA00)","Makefile 빌드 과정에서 생성 → Stage 2가 검사",
          [("+0","Magic (이미지 식별값)","4 B"),("+4","Raw Size (실제 커널 길이)","4 B"),("+8","CRC32 (빌드 시 검증값)","4 B"),("+12","Padding (0 채움)","500 B")],GOLD)
    table(780,740,680,"Disk Address Packet (DAP, 16 B)","Stage 1/2가 작성 → BIOS 디스크 서비스에 전달",
          [("+0","Size (구조 크기)","1 B"),("+1","Reserved (예약)","1 B"),("+2","Sector Count (읽을 개수)","2 B"),("+4","Offset (목적지)","2 B"),("+6","Segment (목적지)","2 B"),("+8","Starting LBA (읽기 시작 섹터)","8 B")],BLUE)
    a.text(50,1067,"Header는 512 B 한 섹터를 예약하지만 실제 필드는 12 B.",15,color=MUTED)
    a.text(780,1067,"실패 후 재시도 전에 DAP 전체를 복원한다.",15,color=MUTED)
    a.save("17_boot_data")

def initialization():
    a=SVG(1540,1040,"부팅과 커널 초기화 — 책임 경계와 준비 조건","부팅 경로는 한 번 실행된다. Kernel Main은 이후 컴포넌트의 초기화를 조정할 뿐, 일반 런타임 API의 계층 규칙을 바꾸지 않는다.")
    a.legend([("control","실행 제어권 인계",315),("dep","초기화 의존 (다음 단계 준비)",570)])
    a.panel(30,150,1480,255,"1  부팅 경로 (런타임 5계층 바깥)","Stage 1/2는 Real Mode에서 BIOS 서비스를 사용하고, Stage 2가 32비트 Protected Mode로 전환한다.")
    xs=[50,345,640,935,1230]; texts=[("BIOS",["첫 섹터 실행"]),("Stage 1",["Stage 2 적재"]),("Stage 2",["E820·커널 CRC32 검사","A20·GDT·스택 준비"]),("Kernel Entry",["레지스터·BSS 초기화","BootInfo 전달"]),("Kernel Main",["BootInfo 검증·복사","초기화 총괄 (L3)"])]
    for i,(x,(t,ls)) in enumerate(zip(xs,texts)):a.box(x,230,260,105,t,ls,GREEN if i==4 else PURPLE,center=True)
    for i,l in enumerate(["0x7C00","0x7E00","0x10000","함수 호출"]):a.arrow([(xs[i]+260,282),(xs[i+1],282)],"control",l,(xs[i]+260+xs[i+1])/2,270)
    a.text(780,366,"PM 진입 전: BIOS 서비스 종료  │  PM 진입 후: 인터럽트 차단 유지",17,bold=True,color=CONTROL,anchor="middle")
    a.panel(30,427,1480,160,"2  Kernel이 받아야 하는 것")
    a.box(50,484,440,79,"BootInfo (원본 0x5000)",["메모리 맵과 부팅 디스크 정보"],GREEN,center=True)
    a.box(550,484,440,79,"적재·검증 완료 커널",["LBA64 / 0x10000 / 최대 256 KiB"],BLUE,center=True)
    a.box(1050,484,440,79,"CPU·Stack 상태",["PM, IF=0, SS/ESP, BSS 초기화 완료"],PURPLE,center=True)
    a.panel(30,605,1480,356,"3  Kernel Main이 조정하는 초기화 — 이후 설계 범위","아래는 요구되는 의존 순서의 개요이며 함수 호출 세부 순서/실제 구현 완료를 뜻하지 않는다.")
    phases=[("① 최소 기반",["세그먼트·권한 전환 (GDT/TSS)","인터럽트·예외 진입 (IDT)","메모리 제약 확인"]),
            ("② 메모리 보호",["주소 변환 (Paging / Page Table)","스택 보호 / 쓰기 보호 (WP)","Heap·예약 Pool"]),
            ("③ 실행 기반",["프로세스 / Scheduler","Lock / Wait Queue","PIC/PIT/IRQ 준비"]),
            ("④ 서비스",["ATA / 파일시스템 / IPC","시스템 콜 연결","사용자 Shell / Ring 3"])]
    for i,(t,ls) in enumerate(phases):
        x=50+367*i
        a.box(x,695,330,142,t,ls,BLUE,center=True)
        if i<3:a.arrow([(x+330,765),(x+367,765)],"dep")
    a.note(50,863,1440,75,["필수 초기화 실패 → 진단 후 안전 중단. 파일시스템 손상 → 기존 읽기 전용/마운트 거부 정책.",
                               "IDT·IRQ·사용자 진입은 각 전제조건 충족 이후에만 활성화한다. BootInfo / GDT는 참조 종료 전 회수하지 않는다."])
    a.text(35,1000,"주의: 기존 구현은 40 KiB 커널 적재. 위 그림은 확정된 v0.4 목표 설계이며 구현·시험 완료 상태가 아니다.",16,color=MUTED)
    a.save("13_boot_initialization_architecture")

if __name__=="__main__":
    components(); sequence(); activity(); memory(); data(); initialization()

import subprocess, pathlib, html
p=pathlib.Path(__file__).parent
base='graph [fontname="Noto Sans CJK KR", bgcolor="white", pad="0.3", nodesep="0.35", ranksep="0.55", labelloc=t, fontsize=20]; node [fontname="Noto Sans CJK KR", shape=box, style="rounded,filled", fillcolor="#eff6ff", color="#64748b", fontsize=13, margin="0.15,0.10"]; edge [fontname="Noto Sans CJK KR", color="#475569", fontsize=11];'
def dot(n,label,body):
    src='digraph G { '+base+' label="'+label+'"; '+body+' }'
    subprocess.run(['dot','-Tsvg','-o',str(p/(n+'.svg'))],input=src,text=True,check=True)
dot('interrupt_components','TODO-04 | 누가 어떤 일을 하는가',r'''
K[label="Kernel Main (L3)\n초기화 순서를 조립",fillcolor="#e0e7ff"]; HW[label="CPU / PIC\n하드웨어 사건",shape=ellipse,fillcolor="#fef3c7"];
subgraph cluster_core {label="L2 Core";color="#94a3b8";style=rounded;
D[label="Descriptor Manager\nGDT · 일반/비상 TSS"]; S[label="ASM Stub\n레지스터 저장·복원"]; I[label="Interrupt Manager\nIDT · IRQ 분기"]; T[label="Timer\n시간 tick"]; B[label="Keyboard\n기존 입력 큐"]; F[label="Fault\nCPU 오류 판단"]; P[label="Emergency Log / Panic\n독립 출력·정지"]; SC[label="Scheduler\n후속 연동",style="rounded,dashed,filled",fillcolor="#f1f5f9"];
{rank=same;D;S;} {rank=same;T;B;F;} S->I[label="Frame"]; I->T[label="IRQ0"]; I->B[label="IRQ1"]; I->F[label="예외"]; F->P[label="커널 오류"]; I->SC[style=dashed,label="최외곽 복귀"]; T->SC[style=dashed,label="tick"]; F->SC[style=dashed,label="사용자 오류"];
}
subgraph cluster_hal {label="L1 HAL (이미 구현)";color="#86a89a";style=rounded;node[fillcolor="#ecfdf5"]; C[label="CPU\nGDT/IDT/IF/CR2"]; PIC[label="PIC\n허용·차단·EOI"]; PIT[label="PIT\n타이머 설정"]; IO[label="Port I/O\n스캔코드 읽기"]; O[label="VGA / UART\n진단 출력"]; {rank=same;C;PIC;PIT;IO;O;} }
{rank=same;K;HW;} K->D; K->I; HW->S[style=dashed,label="일반 진입"]; HW->F[style=dashed,label="#DF (비상 TSS)"]; D->C; I->C; I->PIC; T->PIT; B->IO; F->C; P->C; P->O;
legend[shape=plaintext,label="실선: 함수 호출/설정    점선: 하드웨어 진입 또는 후속 연동"]; O->legend[style=invis];
''')
dot('interrupt_frame','TODO-04 | 저장한 레지스터를 C에서 읽는 방법',r'''
rankdir=LR;
D[label="Descriptor Manager\nGDT 7 × 8B\nNormal TSS 104B\nDF TSS 104B"]; I[label="Interrupt Manager\nIDT 256 × 8B\nirq_depth"];
Fr[shape=plain,label=<<TABLE BORDER="1" CELLBORDER="1" CELLSPACING="0" CELLPADDING="7" COLOR="#94a3b8"><TR><TD BGCOLOR="#dbeafe"><B>Offset</B></TD><TD BGCOLOR="#dbeafe"><B>InterruptFrame (낮은 주소부터)</B></TD><TD BGCOLOR="#dbeafe"><B>저장자</B></TD></TR><TR><TD>0~12</TD><TD>GS / FS / ES / DS</TD><TD>ASM</TD></TR><TR><TD>16~28</TD><TD>EDI / ESI / EBP / ESP_saved</TD><TD>PUSHAD</TD></TR><TR><TD>32~44</TD><TD>EBX / EDX / ECX / EAX</TD><TD>PUSHAD</TD></TR><TR><TD>48 / 52</TD><TD>vector / error code</TD><TD>ASM / CPU</TD></TR><TR><TD>56 / 60 / 64</TD><TD>EIP / CS / EFLAGS</TD><TD>CPU</TD></TR><TR><TD COLSPAN="3" BGCOLOR="#fef3c7">공통 68B · 아래는 Ring3 → Ring0에서만 존재</TD></TR><TR><TD>68 / 72</TD><TD>user ESP / user SS</TD><TD>CPU</TD></TR></TABLE>>];
F[label="FaultRecord\n최근 오류 1개\n값 복사, 포인터 미보관"]; T[label="TimerCounter\nhigh/low 각각 u32\nIRQ0 단일 writer",fillcolor="#ecfdf5"];
I->D[label="selector 참조",style=dashed]; I->Fr[label="호출 중 읽기"]; Fr->F[label="유효 필드 복사"]; I->T[label="IRQ0"]; {rank=same;F;T;}
''')
dot('interrupt_init','TODO-04 | 언제 인터럽트를 켜는가',r'''
A[label="부팅 완료\nIF=0 · PG=0"]; B[label="GDT/TSS 적용\nLGDT → 세그먼트 → LTR"]; C[label="예외 IDT 설치\n0~31, #DF는 task gate"]; Q[shape=diamond,label="Paging 연동?",fillcolor="#fef3c7"]; D[label="후속: 검증한 PD를 DF TSS에 설정\n공통 매핑 확인 후 PG/WP",style="rounded,dashed,filled"]; E[label="PIC 모두 차단\nIRQ gate 등록 · PIT 및 큐 준비"]; F[label="IRQ0/1만 허용\n마지막에 STI",fillcolor="#dcfce7"]; G[label="기존 Kernel Shell"]; H[label="후속: syscall gate, ESP0·user frame 준비\nRing3 진입",style="rounded,dashed,filled"]; X[label="최소 출력 → 정지\nIF=0 / 장치 차단",fillcolor="#fee2e2"];
A->B; B->C[label="성공"]; C->Q[label="성공"]; Q->E[label="이번 단계"]; Q->D[label="후속"]; D->E[label="성공"]; E->F[label="성공"]; F->G; F->H[style=dashed]; B->X[label="실패",color="#b91c1c"]; C->X[label="실패",color="#b91c1c"]; D->X[label="실패",color="#b91c1c"]; E->X[label="실패",color="#b91c1c"]; F->X[label="실패",color="#b91c1c"];
''')
dot('interrupt_fault','TODO-04 | CPU 오류가 발생하면',r'''
A[label="CPU 예외 발생"]; B[shape=diamond,label="#DF (8)?",fillcolor="#fef3c7"]; D[label="Task Gate → DF TSS\n별도 stack / CR3 / entry"]; E[label="독립 비상 marker\n일반 frame 사용 금지"]; S[label="일반 ISR: frame 저장"]; P[shape=diamond,label="#PF (14)?",fillcolor="#fef3c7"]; R[label="CR2 즉시 보존\n오류 주소"]; N[label="CR2 invalid"]; F[label="FaultRecord 완성\n원인/레지스터 값 복사"]; U[shape=diamond,label="사용자 발생 예외 + CPL3\n종료 경로 준비?",fillcolor="#fef3c7"]; T[label="후속: 해당 프로세스 종료\n다른 stack에서 Reaper 회수",style="rounded,dashed,filled",fillcolor="#ecfdf5"]; K[label="Panic 전용 VGA/UART 출력\nHeap / Lock / FS 사용 금지"]; H[label="IF=0 · 영구 정지",fillcolor="#fee2e2"];
A->B; B->D[label="예"]; D->E; E->H; B->S[label="아니오"]; S->P; P->R[label="예"]; P->N[label="아니오"]; R->F; N->F; F->U; U->T[label="예 (후속)",style=dashed]; U->K[label="아니오 (현재)"]; K->H;
''')
# Sequence rendering with deliberately separate rows so messages remain legible.
cols=[105,300,500,700,900,1100]
names=['CPU / ASM','Dispatcher','PIC HAL','Keyboard','Timer','Scheduler (후속)']
rows=[
(0,1,'IRQ1 frame, IF=0, depth=1'),
(1,2,'accept(1)'),(2,1,'true'),
(1,3,'STI → keyboard_handler()'),
(0,1,'IRQ0 진입, IF=0, depth=2'),
(1,2,'accept(0)'),(2,1,'true'),
(1,4,'timer_irq(): tick 증가'),
(4,5,'재스케줄 요청 (후속)'),
(4,1,'처리 완료'),
(1,2,'EOI(0) → depth=1'),
(1,0,'중첩 IRETD (전환 금지)'),
(3,1,'키보드 처리 완료'),
(1,2,'CLI → EOI(1) → depth=0'),
(1,5,'최외곽 + ready + safe 조건 (후속)'),
(1,0,'IRETD / 원래 실행 복귀')]
w,h=1200,930
def esc(x):return html.escape(x)
s=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}"><rect width="100%" height="100%" fill="white"/><defs><marker id="a" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto"><path d="M0 0 L8 4 L0 8Z" fill="#475569"/></marker></defs><g font-family="Noto Sans CJK KR, sans-serif" fill="#172554">', '<text x="30" y="35" font-size="24" font-weight="bold">TODO-04 | 키보드 처리 중 타이머가 끼어드는 경우</text>']
for x,n in zip(cols,names):
    s.append(f'<rect x="{x-82}" y="55" width="164" height="36" rx="6" fill="#dbeafe" stroke="#94a3b8"/><text x="{x}" y="78" font-size="15" text-anchor="middle">{esc(n)}</text><path d="M{x} 91 V825" stroke="#94a3b8" stroke-dasharray="5 5"/>')
s.append('<rect x="15" y="280" width="1170" height="360" rx="8" fill="#ecfdf5" fill-opacity=".55" stroke="#86a89a"/><text x="1150" y="303" font-size="12" text-anchor="end">IRQ0 중첩 구간</text>')
for i,(a,b,t) in enumerate(rows):
    y=125+i*45; x1,x2=cols[a],cols[b]; direction=1 if x2>x1 else -1
    s.append(f'<path d="M{x1} {y} H{x2-direction*8}" stroke="#475569" stroke-width="1.6" marker-end="url(#a)" fill="none"/><text x="{(x1+x2)/2}" y="{y-7}" font-size="12.5" text-anchor="middle" stroke="white" stroke-width="3" paint-order="stroke">{esc(t)}</text>')
s.append('<text x="30" y="865" font-size="15">IRQ1 EOI 전까지 PIC가 낮은 우선순위 IRQ를 차단한다. IRQ0은 IF=0을 유지한다.</text><text x="30" y="892" font-size="15">EOI(0) → EOI(1), depth=0 뒤에만 전환 가능. 가짜 IRQ는 추가 EOI 금지.</text></g></svg>')
(p/'interrupt_irq_sequence.svg').write_text(''.join(s))

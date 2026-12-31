# ToyOS v0.4 공개 API 색인

[인터페이스 통합 규약](INTERFACES_v0.4.md) · 기존 [AD](AD_v0.4.md) · [DD](DD_v0.4.md).

별도 구현 완료로 표시하지 않은 신규 시그니처는 비교·컴파일 검증 가능한 목표 Skeleton이며 실제 구현/ABI 확정은 아니다. 계약 영문 주석은 헤더와 동기화한다.

## src/l1_hal/cpu.h — TODO-03-5 통합

Ring0 only. L2 owns scheduling, page mappings, and runtime GDT/TSS.
Internal scalar ASM symbols are private to C wrappers.

| 시그니처 | 계약 |
|---|---|
| `IrqState cpu_irq_save_disable(void)` | Save normalized IF (0/1), then clear IF. |
| `void cpu_irq_restore(IrqState state)` | Restore IF from an unconsumed token in the same execution context, LIFO. |
| `void cpu_irq_enable(void)` | Set IF. |
| `void cpu_irq_disable(void)` | Clear IF. |
| `void cpu_load_gdt(const void *descriptor)` | Borrow validated descriptor through return; referenced GDT remains live. |
| `void cpu_load_idt(const void *descriptor)` | Apply validated IDTR; referenced IDT remains live. |
| `void cpu_load_tr(uint16_t selector)` | Valid TSS descriptor, Boot only, IF disabled. |
| `void cpu_load_segments(uint16_t code, uint16_t data)` | Reload runtime selectors with safe far transfer; Boot only. |
| `uint32_t cpu_read_cr0(void)` | Read CR0 without modification. |
| `unsigned cpu_read_cr2(void)` | Read page-fault linear address without modification. |
| `PhysAddr cpu_read_cr3(void)` | Return active directory physical base (mask low 12 bits). |
| `void cpu_set_cr3(PhysAddr directory)` | Valid aligned directory, IF off; non-global TLB invalidation. |
| `void cpu_reload_cr3(void)` | Reload current CR3, preserving its value. |
| `void cpu_enable_paging_wp(void)` | Valid CR3/IDT; set PG/WP, preserve other CR0 bits. |
| `void cpu_invlpg(VirtAddr address)` | Invalidate translation; caller owns mapping synchronization. |
| `unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value)` | Atomic exchange on naturally aligned normal RAM; return previous value. |
| `void cpu_idle_wait(void)` | IF initially off; STI/HLT avoids lost wakeup. |
| `_Noreturn void cpu_halt_forever(void)` | Disable interrupts and halt; panic/boot safe. |

## src/l1_hal/port_io.h — TODO-03-5 통합

Ring0 byte/word I/O; device policy remains in device HAL.

| 시그니처 | 계약 |
|---|---|
| `uint8_t inb(uint16_t port)` | Read byte. |
| `void outb(uint16_t port, uint8_t value)` | Write byte. |
| `uint16_t inw(uint16_t port)` | Read word. |
| `void outw(uint16_t port, uint16_t value)` | Write word. |

## src/l1_hal/pic.h — TODO-03-5 통합

8259 PIC mechanism; L2 owns interrupt policy.
의도된 의존: port_io, cpu

| 시그니처 | 계약 |
|---|---|
| `void pic_init_masked(void)` | IF off; remap 0x20/0x28; all masked. |
| `PicResult pic_mask_irq(uint8_t irq)` | Reject IRQ >15 or IRQ2; protect RMW and cascade; restore IF. |
| `PicResult pic_unmask_irq(uint8_t irq)` | Same validation; HAL manages cascade and IF. |
| `uint16_t pic_read_mask(void)` | Protected mask snapshot, master low byte. |
| `PicResult pic_accept_irq(uint8_t irq, bool *accepted)` | Reject invalid IRQ/null output without mutation; handle spurious IRQ7/15. |
| `PicResult pic_eoi(uint8_t irq)` | Reject invalid IRQ; slave then master as required. |
| `void pic_init_keyboard_only(void)` | Legacy baseline compatibility; IF off, only IRQ1 enabled. |

## src/l1_hal/pit.h — TODO-03-3a 구현

Program PIT channel 0; IRQ handler and tick accounting remain L2.

의도된 의존: port_io

| 시그니처 | 계약 |
|---|---|
| `PitResult pit_configure(FrequencyHz hz)` | Boot, IF off; 200Hz requested by timer; reject unsupported divisor. |

## src/l1_hal/serial.h — TODO-03-4a 구현

Bounded emergency serial I/O; no heap/lock.

의도된 의존: port_io, cpu

| 시그니처 | 계약 |
|---|---|
| `SerialResult serial_init(void)` | Boot only, IF off; configure COM1; unavailable device returns an error. |
| `SerialResult serial_try_write(uint8_t byte)` | Bounded polling only; IRQ/panic safe, no waiting on locks. |

## src/l1_hal/vga_hw.h — TODO-03-4b 기존 구현 재사용

VGA text-mode 80×25 cells, memory-mapped at 0xB8000. Each cell contains an 8-bit attribute (high) and 8-bit character (low). After paging, preserve the supervisor writable mapping. L2 Console validates 0..1999 and serializes compound cell/cursor operations.

의도된 의존: port_io

| 시그니처 | 계약 |
|---|---|
| `void vga_hw_write(unsigned index, unsigned short cell)` | Store a complete 16-bit cell; caller ensures valid index. |
| `unsigned short vga_hw_read(unsigned index)` | Read a complete 16-bit cell; caller ensures valid index. |
| `void vga_hw_cursor(unsigned index)` | Write CRTC low/high cursor bytes; caller ensures valid index and serialization. |

## src/l1_hal/ata.h

ATA PIO command mechanism; L2 owns serialization and FS-device binding.

의도된 의존: port_io

| 시그니처 | 계약 |
|---|---|
| `AtaResult ata_probe(AtaDevice device, AtaInfo *out)` | Boot/process; identify concrete bus/device/capacity, no implicit format. |
| `AtaResult ata_read(AtaDevice device, SectorId lba, SectorCount sectors, void *buffer, ByteCount buffer_bytes, SectorCount *done)` | Caller holds L2 transfer serialization; bounded polling; done is partial-transfer exception. |
| `AtaResult ata_write(AtaDevice device, SectorId lba, SectorCount sectors, const void *buffer, ByteCount buffer_bytes, SectorCount *done)` | Same as read; failure may have changed disk; never claim rollback. |
| `AtaResult ata_flush(AtaDevice device)` | Caller serializes; bounded timeout; report durable-transfer failure. |

## src/l2_core/memory/physical_layout.h

Validate E820 and own fixed kernel/user RAM reservations; no dynamic frame allocator.

의도된 의존: core_types, boot_info; no higher calls

| 시그니처 | 계약 |
|---|---|
| `LayoutResult physical_layout_init(const BootInfo *boot)` | Boot only; borrow validated kernel copy, verify full AD reservations and linker symbols. |
| `LayoutResult physical_user_arena_acquire(ProcessId pid, PhysAddr *base)` | Process; one fixed 1MiB arena per live PID; no publication on failure. |
| `LayoutResult physical_user_arena_release(ProcessId pid, PhysAddr base)` | Reaper off-stack; no mappings/references left; zero before reuse. |
| `LayoutResult physical_kernel_stack_acquire(ProcessId pid, VirtAddr *top)` | Process; reserve 16KiB stack and 4KiB guard; guard unmapped by paging. |
| `LayoutResult physical_kernel_stack_release(ProcessId pid, VirtAddr top)` | Reaper only after inactive stack and mapping synchronization. |
| `LayoutResult physical_boot_release(void)` | Boot after kernel copy and GDT replacement; explicit reservation release only. |

## src/l2_core/memory/ptm.h

Page Table Manager internal-to-Paging service; owns PD/PT/metadata/locks, opaque handles.

의도된 의존: core_types; lock, HAL CPU

| 시그니처 | 계약 |
|---|---|
| `PtmResult ptm_init(void)` | Boot before scheduler; initialize 9 PD and 32 PT slots/metadata in NOLOAD memory. |
| `PtmResult ptm_space_create(AddressSpace **out)` | Process; reserve PD and attach current common kernel PDEs atomically. |
| `PtmResult ptm_space_destroy(AddressSpace *space)` | Inactive non-kernel space only; retire mappings and synchronize before reuse. |
| `PtmResult ptm_map(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)` | G/R/T protocols; duplicate map rejected, no partial publication. |
| `PtmResult ptm_unmap(AddressSpace *space, VirtAddr va)` | Remove present mapping; invalidate before release; no implicit empty-table release. |
| `PtmResult ptm_remap(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)` | Existing mapping only; validate permissions then replace/flush. |
| `PtmResult ptm_release_empty(AddressSpace *space, VirtAddr va)` | Explicit empty PT retirement; nonempty table unchanged. |
| `PtmResult ptm_lookup(const AddressSpace *space, VirtAddr va, PhysAddr *pa, uint32_t *flags)` | Protected snapshot, not a retained mapping reference. |
| `PtmResult ptm_root(const AddressSpace *space, PhysAddr *out)` | Valid stable directory address until owning address space retired. |
| `PtmResult ptm_kernel_space(AddressSpace **out)` | Borrow static kernel address space for system lifetime. |

## src/l2_core/memory/paging.h

Public paging facade; sole API for callers outside paging/PTM; no raw PTE access.

의도된 의존: PTM; HAL CPU for activation; core_types

| 시그니처 | 계약 |
|---|---|
| `PagingResult paging_init(void)` | Boot: prepare PTM, selective identity maps and guard; no PG yet; expose kernel directory for DF TSS binding. |
| `PagingResult paging_activate(void)` | Boot: after minimal IDT and DF TSS bound to prepared kernel directory, load CR3 and enable PG/WP. |
| `PagingResult paging_as_create(AddressSpace **out)` | Process; owned space returned, caller must destroy after inactive. |
| `PagingResult paging_as_destroy(AddressSpace *space)` | Reaper; no active context or live mapping references. |
| `PagingResult paging_kernel_space(AddressSpace **out)` | Borrow static kernel address space, never destroy. |
| `PagingResult paging_map(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)` | Valid aligned page; refuse overwrite; preserve map on error. |
| `PagingResult paging_unmap(AddressSpace *space, VirtAddr va)` | Unmap and synchronize; caller still owns physical frame. |
| `PagingResult paging_remap(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)` | Explicit existing map replacement; invalidate and preserve on error. |
| `PagingResult paging_release_empty(AddressSpace *space, VirtAddr va)` | Explicit retirement; reject PT with present entries. |
| `PagingResult paging_lookup(const AddressSpace *space, VirtAddr va, PhysAddr *pa, uint32_t *flags)` | Snapshot only; never grant lifetime or permission by itself. |
| `PagingResult paging_validate_user(const AddressSpace *space, VirtAddr va, ByteCount length, CoreAccess access)` | Walk whole user range; check overflow, both PDE/PTE U/S and write permission. |
| `PagingResult paging_copy_from_user(AddressSpace *space, void *dst, VirtAddr src, ByteCount length)` | Process; validate and protect mapping lifetime through copy; no IRQ wait. |
| `PagingResult paging_copy_to_user(AddressSpace *space, VirtAddr dst, const void *src, ByteCount length)` | Revalidate and stabilize entire range at actual copy-out; no partial output on ordinary failure. |
| `PagingResult paging_directory_pa(const AddressSpace *space, PhysAddr *out)` | Query during spawn; store stable PA in PCB; Scheduler never calls Paging. |

## src/l2_core/memory/heap.h

Kernel allocator over fixed 1MiB arena; 16-byte alignment; private block state.

의도된 의존: lock, physical_layout, core_types

| 시그니처 | 계약 |
|---|---|
| `HeapResult heap_init(void)` | Boot; initialize kernel arena and global lock before first allocation. |
| `HeapResult kmalloc(ByteCount bytes, void **out)` | Process or boot when ready; returned owned block, 16B aligned; no output on failure. |
| `HeapResult kfree(void *memory)` | Process/boot; validate bounds/header/double free; ownership ends on success. |

## src/l2_core/process/pcb.h

Own PCB pool, PID identity and process state; no call to paging, FS, scheduler or IPC.

의도된 의존: core_types; HAL IRQ/atomic only

| 시그니처 | 계약 |
|---|---|
| `PcbResult pcb_init(void)` | Boot; clear eight user PCB slots, PID allocator and separate kernel contexts. |
| `PcbResult pcb_alloc(ProcessId parent, uint8_t priority, ProcessId *pid, Pcb **out)` | Reserve NEW PCB, independent PID; not externally runnable yet. |
| `PcbResult pcb_find(ProcessId pid, Pcb **out)` | Process; protected live retained reference; pair pcb_put. |
| `PcbResult pcb_put(Pcb *pcb)` | Release retained reference; not an implicit reclaim. |
| `PcbResult pcb_bind_execution(Pcb *pcb, AddressSpace *space, PhysAddr directory, PhysAddr arena, VirtAddr stack_top, VirtAddr saved_esp)` | NEW only. Borrow prepared resources until scheduler_publish commits. Creator unwinds every failed spawn. |
| `PcbResult pcb_execution(const Pcb *pcb, PcbExecution *out)` | Pointer-free snapshot only. Addresses grant no lifetime. Use pcb_space_acquire for a retained address space. |
| `PcbResult pcb_snapshot(const Pcb *pcb, PcbSnapshot *out)` | Copy observation; no raw mutable fields. |
| `PcbResult pcb_make_ready(Pcb *pcb)` | Scheduler-only, IRQ-save protected; NEW/BLOCKED to READY after queue coordination; RUNNING uses pcb_suspend. |
| `PcbResult pcb_start_running(Pcb *pcb)` | Scheduler-only, READY to RUNNING; reset aging boost under same protection. |
| `PcbResult pcb_suspend(Pcb *pcb, VirtAddr saved_esp, uint8_t blocked)` | Scheduler-only; commit the completed saved frame and RUNNING to READY/BLOCKED transition with queues; exact C/NASM continuation-write ordering reviewed in DD. |
| `PcbResult pcb_mark_terminated(Pcb *pcb, int32_t code)` | Scheduler-only; mark terminal and preserve exit code without freeing. |
| `PcbResult pcb_exit_code(const Pcb *pcb, int32_t *out)` | Terminated only, copy recorded status for Reaper. |
| `PcbResult pcb_account(Pcb *pcb, TickCount cpu_delta, TickCount ready_delta, uint8_t switched, uint8_t effective_priority)` | Scheduler-only protected observation update, no general field setter. |
| `PcbResult pcb_release(Pcb *pcb)` | NEW rollback or TERMINATED off-stack after external resources released and no other retained references. |
| `PcbResult pcb_space_acquire(Pcb *pcb, AddressSpace **out)` | Retained address space of a live PCB. Reject pending teardown. Pair with pcb_space_put before releasing the PCB. |
| `PcbResult pcb_space_put(Pcb *pcb, AddressSpace *space)` | Release one prior space acquire. Owner must defer destruction while borrowed by retained clients. |

## src/l2_core/process/context_switch.h

Software context switch mechanism, no policy; C/NASM frame byte layout requires DD-C23 review.

의도된 의존: HAL CPU; core_types

| 시그니처 | 계약 |
|---|---|
| `ContextResult context_build_user(VirtAddr kernel_stack_top, VirtAddr user_entry, VirtAddr user_stack, VirtAddr *saved_esp)` | NEW process, validated user entry/stack; synthesize correct CPL3 frame, IF/IOPL. |
| `void context_switch_kernel(Pcb *old, VirtAddr new_saved_esp, PhysAddr new_directory, VirtAddr new_stack_top)` | IF off; save old continuation via PCB-owner action (never an exposed field pointer), switch CR3/ESP0/ESP; exact frame/continuation ABI deferred to DD-C23. |
| `_Noreturn void context_enter_first(VirtAddr saved_esp, PhysAddr directory, VirtAddr stack_top)` | Valid initial frame, no caller return. |

## src/l2_core/process/scheduler.h

Own run queues, safe-point preemption, current context and priority changes. No Lock/Paging/Service call.

의도된 의존: PCB, context_switch, HAL IRQ/CPU

| 시그니처 | 계약 |
|---|---|
| `SchedResult scheduler_init(void)` | Boot before interrupts enabled; create separate idle/kernel context; 8 queues. |
| `SchedResult scheduler_publish(Pcb *pcb)` | NEW -> READY publication transfers cleanup duty to the process lifecycle. Failure leaves creator responsible. |
| `SchedResult scheduler_current(ProcessId *out)` | Bounded snapshot for process context; idle/kernel distinct. |
| `SchedResult scheduler_current_execution(PcbExecution *out)` | Pointer-free execution snapshot. Address validity is bounded by the pinned execution context. |
| `void scheduler_tick(void)` | IRQ-safe, 200Hz; account/aging/need_resched only; no blocking. |
| `void scheduler_irq_return(InterruptFrame *frame)` | EOI already complete; user preemption or safe kernel return only. |
| `SchedResult scheduler_yield(void)` | Process safe point; yield and resume when scheduled. |
| `SchedResult scheduler_sleep(TickDuration ticks)` | Process only; overflow-safe wake deadline. |
| `SchedResult scheduler_cond_resched(void)` | Safe point: no held locks, preempt_count/IRQ depth zero; otherwise defer. |
| `void scheduler_preempt_disable(void)` | Per-context nesting; IRQ state not changed. |
| `void scheduler_preempt_enable(void)` | Restore nesting; never implicit unsafe switch. |
| `SchedResult scheduler_block_current(WaitQueue *queue, uint32_t irq_flags)` | Atomic check/register/block handshake; caller holds IRQ-save scope, consumes token on success, recheck on wake. |
| `SchedResult scheduler_wake_one(WaitQueue *queue)` | IRQ-save scope; remove waiter and publish READY; no blocking. |
| `SchedResult scheduler_wake_all(WaitQueue *queue)` | IRQ-save scope; no blocking. |
| `SchedResult scheduler_donation_set(ProcessId owner, uint32_t source, uint8_t priority)` | Called by Lock Manager under protected state; direct per-source donation, not chain. |
| `SchedResult scheduler_donation_clear(ProcessId owner, uint32_t source)` | Recompute effective priority from remaining sources and aging. |
| `SchedResult scheduler_terminate_current(int32_t code)` | Process/exception path mark non-runnable, record code; no freeing active stack. |
| `SchedResult scheduler_take_terminated(Pcb **out)` | Reaper; only inactive terminated PCB; exclusive cleanup claim. |
| `SchedResult scheduler_snapshot(PcbSnapshot *out, EntryCount capacity, EntryCount *count)` | Process; copy bounded observed entries; no kernel references exposed. |

## src/l2_core/process/wait_queue.h

Opaque wait-queue owner; create static-slot handles; Scheduler owns atomic waiter transitions.

의도된 의존: core_types; HAL IRQ

| 시그니처 | 계약 |
|---|---|
| `WaitResult wait_queue_init(void)` | Boot; initialize pool or owner-provided storage contract in DD. |
| `WaitResult wait_queue_create(WaitQueue **out)` | Boot/process; empty queue; owner must destroy. |
| `WaitResult wait_queue_destroy(WaitQueue *queue)` | No waiters or references; caller holds lifetime protection. |

## src/l2_core/process/exit_record.h

Separate exit record lifetime from PCB; reserve before READY, consume targeted record.

의도된 의존: core_types; scheduler, wait_queue

| 시그니처 | 계약 |
|---|---|
| `ExitRecordResult exit_record_init(void)` | Boot; static record storage. |
| `ExitRecordResult exit_record_reserve(ProcessId parent, ProcessId child)` | NEW; must succeed before PID publish; fail on collision/exhaustion. |
| `ExitRecordResult exit_record_cancel(ProcessId child)` | Spawn rollback before publication only. |
| `ExitRecordResult exit_record_complete(ProcessId child, int32_t code)` | Reaper normal context after resources gone; publish and wake parent. |
| `ExitRecordResult exit_record_wait(ProcessId parent, ProcessId child, int32_t *code)` | Process; targeted child only; block atomically and consume. |
| `ExitRecordResult exit_record_try_wait(ProcessId parent, ProcessId child, int32_t *code)` | Nonblocking; E_AGAIN equivalent if pending; consume on success. |
| `ExitRecordResult exit_record_orphan(ProcessId parent)` | Reaper; detach/reclaim pending records without stale references. |

## src/l2_core/sync/lock.h

Common blocking lock owner; pre-scheduler IRQ-save/restore mode, no spin/hybrid policy.

의도된 의존: scheduler, wait_queue, HAL IRQ/atomic

| 시그니처 | 계약 |
|---|---|
| `LockResult lock_init(void)` | Boot; initialize lock storage; no scheduler required. |
| `LockResult lock_create(KernelLock **out)` | Boot/process; owned opaque lock; static capacity remains DD choice. |
| `LockResult lock_destroy(KernelLock *lock)` | Only free lock without waiters; owner lifetime protected. |
| `LockResult lock_acquire(KernelLock *lock)` | Process only after scheduler ready; atomic waiter registration and direct donation; boot mode IRQ-save. |
| `LockResult lock_try_acquire(KernelLock *lock)` | No sleep, busy on owned; not a general IRQ-safe lock. |
| `LockResult lock_release(KernelLock *lock)` | Owner only; restore saved IF in boot mode, wake waiters/recompute donations in runtime. |
| `LockResult lock_enable_blocking(void)` | Boot after scheduler ready and no outstanding boot locks. |

## src/l2_core/interrupt/interrupt_control.h

Own runtime IDT/gates and IRQ dispatch; registration is boot composition, not upper-layer call.

의도된 의존: HAL CPU/PIC; timer, scheduler, fault

| 시그니처 | 계약 |
|---|---|
| `InterruptResult interrupts_init_early(void)` | Boot, IF off; install kernel exception gates and DF task gate before Paging. |
| `InterruptResult interrupts_register_syscall(VirtAddr entry_address)` | Boot composition only, DPL3 int 0x80 gate; no L4 C dependency. |
| `InterruptResult interrupts_init_devices(void)` | Boot; PIC masked, add IRQ0/IRQ1 handlers; no sti. |
| `InterruptResult interrupts_start(void)` | Boot once all required handlers and Core ready; unmask intended lines and enable IF. |
| `void interrupt_dispatch(InterruptFrame *frame)` | Stub boundary, normalize IRQ/exception, EOI before scheduling, no blocking. |

## src/l2_core/interrupt/descriptors.h

Own runtime GDT/TSS/DF TSS descriptor contents; HAL loads them; boot GDT lifetime respected.

의도된 의존: HAL CPU; core_types

| 시그니처 | 계약 |
|---|---|
| `DescriptorResult descriptors_init(VirtAddr initial_stack, VirtAddr df_stack)` | Boot, IF off, PG=0; install kernel/user segments and normal/DF TSS, emergency stack; bind final directory before PG. |
| `bool descriptors_is_ready(void)` | Read-only boot readiness; false until GDT, segments and TR are installed. |
| `DescriptorResult descriptors_bind_df_directory(PhysAddr directory)` | Boot before paging; install verified kernel directory in emergency TSS. |

## src/l2_core/interrupt/fault.h

Exception classification/diagnostic; user termination vs kernel fail-stop.

의도된 의존: scheduler, log, HAL CPU read CR2

| 시그니처 | 계약 |
|---|---|
| `void fault_dispatch(InterruptFrame *frame)` | Exception; user fault terminates only current process and switches off-stack; kernel fault panic. |
| `_Noreturn void fault_double_fault(void)` | Dedicated task gate/stack, no heap/lock/FS. |

## src/l2_core/interrupt/timer.h

PIT tick accounting and Scheduler notification; no hardware register programming outside HAL.

의도된 의존: HAL PIT; scheduler

| 시그니처 | 계약 |
|---|---|
| `TimerResult timer_init(void)` | Boot, request PIT 200Hz; interrupts remain masked. |
| `void timer_irq(void)` | IRQ0, increment tick and notify scheduler; dispatcher handles EOI. |
| `TickCount timer_get_ticks(void)` | Atomic bounded snapshot on 32-bit CPU; never wait in IRQ. |

## src/l2_core/console/log.h

Bounded diagnostic output, no dependency on heap/FS in emergency path.

의도된 의존: HAL VGA/Serial; existing console (normal only)

| 시그니처 | 계약 |
|---|---|
| `LogResult log_init(void)` | Boot; minimum VGA diagnostic usable before full services. |
| `LogResult log_write(LogLevel level, const char *module, const char *text, ByteCount length)` | Borrow bounded kernel buffers; normal context; no user pointers. |
| `void log_emergency(const char *text, ByteCount length)` | IRQ/exception/panic safe; bounded best-effort direct output, no lock. |
| `_Noreturn void kernel_panic(const char *reason, const InterruptFrame *frame)` | Fail-stop; disable IRQ, minimal diagnostic, halt forever. |

## src/l2_core/console/console_io.h

Core keyboard/console mechanism; foreground user ownership lies in L3.

의도된 의존: existing console, keyboard, scheduler/wait_queue

| 시그니처 | 계약 |
|---|---|
| `ConsoleResult console_io_init(void)` | Boot before device IRQ; initialize input wait state while preserving baseline console. |
| `ConsoleResult console_read_bytes(void *buffer, ByteCount capacity, ByteCount *read)` | Process; block/recheck atomically; caller L3 verifies foreground. |
| `ConsoleResult console_try_read_bytes(void *buffer, ByteCount capacity, ByteCount *read)` | Process nonblocking; AGAIN if empty. |
| `ConsoleResult console_write_bytes(const void *buffer, ByteCount length)` | Bounded kernel buffer and output serialization, no user pointers. |
| `void console_notify_input_irq(void)` | IRQ-safe wakeup notification after accepted keyboard data; no blocking. |

## src/l2_core/storage/block.h

4KiB blocks, bitmap/cache and serialized ATA transactions; never write boot image.

의도된 의존: HAL ATA, Lock Manager

| 시그니처 | 계약 |
|---|---|
| `BlockResult block_init(uint8_t fs_channel, uint8_t fs_drive, uint8_t boot_channel, uint8_t boot_drive)` | Boot: identify distinct 64MiB FS device, reject same/unknown/undersized drive; no format. |
| `BlockResult block_alloc(BlockId *out)` | Process; First Fit under metadata lock, reserve before publication. |
| `BlockResult block_free(BlockId block)` | Process; only unreferenced allocated block after durable parent unlink. |
| `BlockResult block_read(BlockId block, void *buffer, ByteCount capacity)` | Process; exactly 4096B to kernel buffer; synchronize cache/ATA. |
| `BlockResult block_write(BlockId block, const void *buffer, ByteCount length)` | Process; exactly 4096B write-through; invalidate cache on I/O failure. |
| `BlockResult block_flush(void)` | Process; serialize ATA flush, return persistence errors. |
| `BlockResult block_rebuild_bitmap(const uint8_t *verified_bitmap, ByteCount length)` | Mount recovery only; after complete unambiguous ownership scan, no speculative frees. |

## src/l2_core/storage/btree.h

Logical-to-physical B+ Tree; node size 4KiB; no redistribution/merge.

의도된 의존: block; core_types

| 시그니처 | 계약 |
|---|---|
| `BtreeResult tree_search(BlockId root, uint32_t logical, BlockId *physical)` | Borrow stable tree root under FsCore-owned inode serialization; no allocation. |
| `BtreeResult tree_insert(BlockId *root, uint32_t logical, BlockId physical)` | Insert unique mapping, split as needed; commit root on success; existing valid root preserved on recoverable failure. |
| `BtreeResult tree_delete(BlockId *root, uint32_t logical, BlockId *removed)` | Remove logical key, update separators/links, collapse empty/root; caller frees data after durable unlink. |
| `BtreeResult tree_validate(BlockId root)` | Verify bounds, sorted keys, separator/leaf depth, cycles and leaf links; mount scan. |
| `BtreeResult tree_remove_all(BlockId *root)` | Delete tree/data references and reclaim with durable ordering; on I/O failure report partial/uncertain state. |

## src/l2_core/storage/inode.h

Own inode slots/bitmap and records, provide value snapshots; raw disk layout deferred.

의도된 의존: block, core_types

| 시그니처 | 계약 |
|---|---|
| `InodeResult inode_init(void)` | Mount, validate format and initialize 64-slot inode manager. |
| `InodeResult inode_reserve(InodeKind kind, InodeId *out)` | Process; reserve unpublished inode under internal metadata lock. |
| `InodeResult inode_snapshot(InodeId id, InodeInfo *out)` | Protected snapshot; not an ownership reference. |
| `InodeResult inode_publish(InodeId id, const InodeInfo *record)` | Commit prepared record, enforce owned identity/type/ranges and ordering; no direct fields. |
| `InodeResult inode_reclaim(InodeId id)` | No directory/open/tree references; after links/root durably removed. |

## src/l2_core/storage/directory.h

Directory name-to-inode mapping; composed by FsCore, no raw dir record exposure.

의도된 의존: inode, btree, block

| 시그니처 | 계약 |
|---|---|
| `DirResult dir_lookup(InodeId directory, const char *name, ByteCount length, InodeId *out)` | Borrow bounded component, validate 1..31B; no path separator or duplicate. |
| `DirResult dir_insert(InodeId directory, const char *name, ByteCount length, InodeId child)` | FsCore operation under directory/inode ordering; ensure uniqueness, durably publish after child prepared. |
| `DirResult dir_remove(InodeId directory, const char *name, ByteCount length, InodeId *removed)` | Remove reference durably before inode/block reclaim. |
| `DirResult dir_list(InodeId directory, uint32_t start, DirEntry *out, EntryCount capacity, EntryCount *count)` | Copy bounded value entries while protected; no record pointer returned. |
| `DirResult dir_is_empty(InodeId directory, uint8_t *out)` | Protected emptiness check for deletion; do not count logical dot entries. |

## src/l2_core/storage/fs_core.h

Compose inode/directory/B+ Tree/block operations with ordered file/metadata locks; no FD or upper policy.

의도된 의존: directory, inode, btree, block, lock

| 시그니처 | 계약 |
|---|---|
| `FsCoreResult fs_core_mount(void)` | Boot: validate superblock, scan refs/bitmap, limited recovery; RO or refuse ambiguous damage; never autoformat. |
| `FsCoreResult fs_core_lookup(const char *path, ByteCount length, InodeId *out)` | Bounded root-relative/absolute path resolution, no escape above root. |
| `FsCoreResult fs_core_create(const char *path, ByteCount length, uint8_t directory, InodeId *out)` | Prepare inode/data, publish dir entry last; rollback before commit. |
| `FsCoreResult fs_core_delete(const char *path, ByteCount length)` | Refuse open/nonempty object; remove reference durably before reclaim. |
| `FsCoreResult fs_core_open_ref(InodeId id, FsOpenFile **out)` | Retain validated inode reference; prevents delete; opaque file reference. |
| `FsCoreResult fs_core_close_ref(FsOpenFile *file)` | Consume caller-owned reference, not inode deletion. |
| `FsCoreResult fs_core_read(FsOpenFile *file, ByteOffset offset, void *buffer, ByteCount capacity, ByteCount *done)` | Process; partial count valid only on explicitly partial result. |
| `FsCoreResult fs_core_write(FsOpenFile *file, ByteOffset offset, uint8_t append, const void *buffer, ByteCount length, ByteCount *done, ByteOffset *end)` | Append EOF acquired under file lock; return actual end and count; partial disk writes possible. |
| `FsCoreResult fs_core_stat(InodeId id, InodeInfo *out)` | Value snapshot. |
| `FsCoreResult fs_core_list(InodeId directory, uint32_t start, DirEntry *out, EntryCount capacity, EntryCount *count)` | Copy entries with type/size/name. |

## src/l2_core/storage/fd.h

Own per-process descriptor/open-file state and serialized offset; no direct PCB-field or console policy access.

의도된 의존: fs_core; core_types; lock

| 시그니처 | 계약 |
|---|---|
| `FdResult fd_table_create(ProcessId pid)` | Spawn: reserve table (16 FD) with 0/1/2 console; no PID publication. |
| `FdResult fd_table_destroy(ProcessId pid)` | Reaper: close all open file refs before PCB release. |
| `FdResult fd_open(ProcessId pid, InodeId inode, uint32_t flags, FileDescriptor *out)` | Validate flags, retain file ref, commit lowest free slot. |
| `FdResult fd_close(ProcessId pid, FileDescriptor fd)` | Validate PID+descriptor; release file ref, consume descriptor; reserved console policy fixed. |
| `FdResult fd_kind(ProcessId pid, FileDescriptor fd, FdKind *out)` | Validate live table/slot; value snapshot only, actual I/O revalidates. |
| `FdResult fd_read(ProcessId pid, FileDescriptor fd, void *buffer, ByteCount capacity, ByteCount *done)` | File FD only; update offset by actual transferred bytes while serialized. |
| `FdResult fd_write(ProcessId pid, FileDescriptor fd, const void *buffer, ByteCount length, ByteCount *done)` | File FD only; append atomic at EOF; update offset by actual result. |
| `FdResult fd_seek(ProcessId pid, FileDescriptor fd, SeekDelta offset, uint8_t whence, ByteOffset *position)` | File FD only; validate range and overflow; no data modification. |
| `FdResult fd_stat(ProcessId pid, FileDescriptor fd, InodeInfo *out)` | File FD only; copy metadata snapshot. |

## src/l2_core/ipc/ipc_objects.h

Own IPC slot/generation/lifetime/ref protection, not payload or generic object system.

의도된 의존: core_types; lock

| 시그니처 | 계약 |
|---|---|
| `IpcObjectResult ipc_objects_init(void)` | Boot: initialize separate MQ/SHM tables. |
| `IpcObjectResult ipc_object_reserve(ProcessId owner, IpcKind kind, IpcId *id, IpcObject **out)` | Reserve unpublished slot, validate generation reuse; manager owns record. |
| `IpcObjectResult ipc_object_publish(IpcObject *object)` | Complete initialized object becomes discoverable; no partial publication. |
| `IpcObjectResult ipc_object_cancel(IpcObject *object)` | Roll back unpublished reservation only. |
| `IpcObjectResult ipc_object_acquire(IpcId id, IpcKind kind, IpcObject **out)` | Validate kind/generation/destroy state; retained ref acquired before unlock. |
| `IpcObjectResult ipc_object_request_destroy(IpcObject *object, ProcessId requester)` | Verify owner; block new acquires; wake policy handled by concrete module. |
| `IpcObjectResult ipc_object_put(IpcObject *object)` | Release retained ref; final recycle only after concrete teardown, not automatic free. |
| `IpcObjectResult ipc_object_retire(IpcObject *object)` | Destroy pending, no remaining calls/attachments/payload; release slot. |

## src/l2_core/ipc/message_queue.h

16 queues, 16 messages each, 256B max; copies payload; FIFO and atomic block/wakeup.

의도된 의존: ipc_objects, lock, scheduler, wait_queue

| 시그니처 | 계약 |
|---|---|
| `MsgResult msg_create(ProcessId owner, IpcId *out)` | Process; reserve/init/publish queue, return ID only after complete. |
| `MsgResult msg_send(ProcessId sender, IpcId queue, const void *kernel_data, ByteCount length)` | Blocking process; input kernel snapshot valid through call, no raw user pointer. |
| `MsgResult msg_try_send(ProcessId sender, IpcId queue, const void *kernel_data, ByteCount length)` | Process; no sleep, AGAIN if full. |
| `MsgResult msg_receive(ProcessId receiver, IpcId queue, void *kernel_data, ByteCount capacity, ByteCount *length)` | Blocking process; bounded kernel buffer, insufficient capacity does not dequeue. |
| `MsgResult msg_try_receive(ProcessId receiver, IpcId queue, void *kernel_data, ByteCount capacity, ByteCount *length)` | Process; no sleep, AGAIN if empty. |
| `MsgResult msg_destroy(ProcessId requester, IpcId queue)` | Owner only; mark pending, wake waiters with destroyed status, retire after refs gone. |
| `MsgResult msg_cleanup_process(ProcessId pid)` | Reaper; terminate calls/owned queues and release refs without harming unrelated live owners. |

## src/l2_core/ipc/shared_memory.h

256KiB frame pool, shared VA window and attachment tracking; no arbitrary physical pointer exposure.

의도된 의존: ipc_objects, paging, lock

| 시그니처 | 계약 |
|---|---|
| `ShmResult shm_init(void)` | Boot: initialize frame bitmap and descriptor storage; zero before publish/reuse. |
| `ShmResult shm_create(ProcessId owner, ByteCount bytes, IpcId *out)` | Reserve ceil(bytes/page) zeroed frames and descriptor; commit ID on success. |
| `ShmResult shm_attach(ProcessId pid, AddressSpace *space, IpcId id, VirtAddr *va)` | Process; hold object ref, map into shared window; rollback every partial map on failure. |
| `ShmResult shm_detach(ProcessId pid, AddressSpace *space, IpcId id, VirtAddr va)` | Validate attachment, unmap+TLB sync before ref decrement and possible recycle. |
| `ShmResult shm_destroy(ProcessId requester, IpcId id)` | Owner only; pending deletion blocks new attach, existing mappings remain valid. |
| `ShmResult shm_cleanup_process(ProcessId pid, AddressSpace *space)` | Reaper; mark owned objects pending, detach before space destroyed, retain other live attachments. |

## src/l3_services/memory_access.h

Sole user-buffer validation and copy-in/out service; L4 cannot access paging or PCB directly.

의도된 의존: L2 Paging/PCB/Scheduler

| 시그니처 | 계약 |
|---|---|
| `MemAccessResult memory_check_user(VirtAddr va, ByteCount length, uint8_t writable)` | Current live user process; validate complete span/overflow, no lifetime guarantee after return. |
| `MemAccessResult memory_copy_in(void *kernel_dst, VirtAddr user_src, ByteCount length)` | Process; revalidate while mapping lifetime protected, snapshot input before possible blocking. |
| `MemAccessResult memory_copy_out(VirtAddr user_dst, const void *kernel_src, ByteCount length)` | Process; revalidate during actual copy, no kernel-address exposure. |
| `MemAccessResult memory_copy_string(char *kernel_dst, ByteCount capacity, VirtAddr user_src, ByteCount *length)` | Bounded NUL search, copy snapshot; reject unterminated/bad range; length excludes NUL. |

## src/l3_services/console_service.h

Foreground policy; always coordinate with Process Service; no reverse Process Service call.

의도된 의존: L2 Console I/O; L2 PCB lookup when needed

| 시그니처 | 계약 |
|---|---|
| `ConsoleServiceResult console_service_init(void)` | Boot before user launch; initial kernel console owner. |
| `ConsoleServiceResult console_service_set_foreground(ProcessId shell, ProcessId foreground)` | Authorized shell/process composition; validate current owner and new live PID. |
| `ConsoleServiceResult console_service_restore(ProcessId exiting)` | On exit/fault restore live shell ownership; no input competition. |
| `ConsoleServiceResult console_service_read(ProcessId caller, void *buffer, ByteCount capacity, ByteCount *done)` | Process; foreground only; recheck ownership on wake; input kernel buffer. |
| `ConsoleServiceResult console_service_write(const void *buffer, ByteCount length, ByteCount *done)` | Process; output kernel snapshot, not user pointer. |
| `ConsoleServiceResult console_service_clear(ProcessId caller)` | Process, validate console access; delegate to L2 clear. |

## src/l3_services/fs_service.h

File/console descriptor service, path and access policy, copy and length contracts; buffers are kernel snapshots.

의도된 의존: L2 FD/FsCore; L3 Console Service

| 시그니처 | 계약 |
|---|---|
| `FsResult fs_mount(void)` | Boot: mount separate FS; no autoformat; return read-only or failure according to Core result. |
| `FsResult fs_create(ProcessId caller, const char *path, ByteCount length)` | Process; bounded path, validate output permissions. |
| `FsResult fs_mkdir(ProcessId caller, const char *path, ByteCount length)` | Process; create directory atomically or fail. |
| `FsResult fs_delete(ProcessId caller, const char *path, ByteCount length)` | Process; reject open/nonempty objects. |
| `FsResult fs_open(ProcessId caller, const char *path, ByteCount length, uint32_t flags, FileDescriptor *out)` | Process; optional create flag; validate FD/mode before publication. |
| `FsResult fs_close(ProcessId caller, FileDescriptor fd)` | Process; validate descriptor ownership, release retained file. |
| `FsResult fs_read(ProcessId caller, FileDescriptor fd, void *kernel_buffer, ByteCount capacity, ByteCount *done)` | Dispatch validated console/file FD; partial count only on partial result. |
| `FsResult fs_write(ProcessId caller, FileDescriptor fd, const void *kernel_buffer, ByteCount length, ByteCount *done)` | Validated file or console; append flag honored by Core; partial count reported. |
| `FsResult fs_seek(ProcessId caller, FileDescriptor fd, SeekDelta offset, uint8_t whence, ByteOffset *position)` | Kernel/internal service, not mandatory syscall. |
| `FsResult fs_stat(ProcessId caller, const char *path, ByteCount length, ServiceFileInfo *out)` | Copy value metadata; no raw inode. |
| `FsResult fs_listdir(ProcessId caller, const char *path, ByteCount length, uint32_t start, ServiceDirEntry *out, EntryCount capacity, EntryCount *count)` | Bounded metadata value copy to kernel buffer. |
| `FsResult fs_cleanup_process(ProcessId pid)` | Reaper; release all FD references before PCB. |
| `FsResult fs_image_open(const char *path, ByteCount length, FsImageReader **out)` | Loader-only trusted kernel read handle, no user FD consumed; retain inode and reject directories. |
| `FsResult fs_image_read(FsImageReader *reader, ByteOffset offset, void *buffer, ByteCount capacity, ByteCount *done)` | Loader-only; validated kernel buffer, no user FD or caller PID dependency. |
| `FsResult fs_image_close(FsImageReader *reader)` | Loader-only; release reference on every success/failure path. |

## src/l3_services/process_loader.h

Load independent flat user binary from FS Service; prepare app arena, mappings, stack and entry but do not publish PID.

의도된 의존: L3 FS Service; L2 Paging/Physical Layout/Context

| 시그니처 | 계약 |
|---|---|
| `LoaderResult loader_prepare(ProcessId caller, const char *path, ByteCount path_length, const char *const *argv, EntryCount argc, LoaderTarget *target, LoaderImage *out)` | Kernel snapshots only; validate header/ranges, argc<=16, prepare BSS/stack/heap; rollback partial mappings before returning failure. |
| `LoaderResult loader_discard(LoaderTarget *target)` | Spawn rollback or reaper only; target inactive; retire prepared mappings, no PCB mutation. |

## src/l3_services/process_service.h

Compose PCB/arena/PD/loader/FD/exit record, commit READY last; user does not see NEW object.

의도된 의존: L3 Process Loader, Console Service; L2 PCB/Paging/Physical Layout/Scheduler/FD/Exit Record/Context

| 시그니처 | 계약 |
|---|---|
| `ProcessServiceResult process_service_init(void)` | Boot; prepare process-service state before spawning. |
| `ProcessServiceResult process_current(ProcessId *out)` | Process; current live user identity. |
| `ProcessServiceResult process_spawn(ProcessId caller, const char *path, ByteCount path_length, const char *const *argv, EntryCount argc, uint8_t foreground, ProcessId *out)` | Kernel input snapshots; reserve resources/record, prepare context, publish READY/PID only after all success; reverse rollback. |
| `ProcessServiceResult process_exit(ProcessId caller, int32_t code)` | Current process only; mark terminated and arrange off-stack switch; success never resumes user execution. |
| `ProcessServiceResult process_wait_pid(ProcessId caller, ProcessId child, ServiceMode mode, int32_t *code)` | Target child only; consume record, nonblocking AGAIN when pending. |
| `ProcessServiceResult process_yield(void)` | Process safe point, delegate Scheduler. |
| `ProcessServiceResult process_sleep(TickDuration ticks)` | Process, validated duration and wake deadline. |
| `ProcessServiceResult process_get_ticks(TickCount *out)` | Value snapshot of timer; ABI wrapper narrows or copies as defined. |
| `ProcessServiceResult process_ps(ServiceProcessInfo *out, EntryCount capacity, EntryCount *count)` | Bounded snapshot of mandatory observation fields. |

## src/l3_services/ipc_service.h

User-facing IPC policy via value IDs; no user pointers, kernel snapshots only.

의도된 의존: L2 Message Queue/SHM/Scheduler/PCB

| 시그니처 | 계약 |
|---|---|
| `IpcServiceResult ipc_msg_create(ProcessId caller, IpcId *out)` | Current owner, publish initialized queue only. |
| `IpcServiceResult ipc_msg_send(ProcessId caller, IpcId id, const void *buffer, ByteCount length, ServiceMode mode)` | Snapshot input before block; validate max 256B. |
| `IpcServiceResult ipc_msg_receive(ProcessId caller, IpcId id, void *buffer, ByteCount capacity, ServiceMode mode, ByteCount *length)` | Buffer is kernel-owned; bounded; L4 revalidates user copy-out; dequeue only after kernel receive success. |
| `IpcServiceResult ipc_msg_destroy(ProcessId caller, IpcId id)` | Verify owner, mark pending, wake waiters. |
| `IpcServiceResult ipc_shm_create(ProcessId caller, ByteCount length, IpcId *out)` | Validate size, zero and publish. |
| `IpcServiceResult ipc_shm_attach(ProcessId caller, IpcId id, VirtAddr *out)` | Valid current address space, return only user VA; rollback partial map. |
| `IpcServiceResult ipc_shm_detach(ProcessId caller, IpcId id, VirtAddr va)` | Validate own attachment and unmap before ref release. |
| `IpcServiceResult ipc_shm_destroy(ProcessId caller, IpcId id)` | Owner request; preserve live other attachments. |
| `IpcServiceResult ipc_cleanup_process(ProcessId pid)` | Reaper before paging/PCB free; cleanup owned and borrowed IPC references. |

## src/l3_services/reaper.h

Off-stack cleanup coordinator; never run from IRQ/fault or on victim stack.

의도된 의존: L3 FS/IPC/Console Service; L2 Scheduler, PCB, Paging, Physical Layout, Exit Record

| 시그니처 | 계약 |
|---|---|
| `ReaperResult reaper_init(void)` | Boot; initialize cleanup execution context before user processes. |
| `ReaperResult reaper_run_one(void)` | Normal context, claim terminated inactive PCB; restore console, cleanup FD/IPC, unmap/free resources, then publish exit record and reclaim PCB. |

## src/l3_services/kernel_main_target.h

v0.4 Bootloader to Kernel Main boundary replacement; baseline kernel_main(void) remains active until coordinated migration.

의도된 의존: L2 BootInfo value + Physical Layout; composition edge only

| 시그니처 | 계약 |
|---|---|
| `BootImportResult bootinfo_import(const BootInfo *raw, const BootInfo **owned_copy)` | Boot, IF=0; validate magic/version/count and copy into kernel static storage; returned immutable borrowed copy, no raw alias retained. |
| `_Noreturn void kernel_main(const BootInfo *boot)` | Target cdecl entry; import BootInfo, explicit init gates, no return; NOT the baseline signature. |

## src/l4_syscall/syscall.h

L4 ABI/number dispatch; depends only on L3 public value/API headers. C/NASM frame and gate wiring reviewed before use.

의도된 의존: L3 Memory Access, Process, FS, Console, IPC Service; UAPI

| 시그니처 | 계약 |
|---|---|
| `int32_t syscall_dispatch(uint32_t number, uint32_t args_va)` | Called only by Ring0 syscall assembly entry; snapshot and validate packet/nested input, dispatch L3, revalidate copy-out, map module errors. |

## user/include/toyos_syscall.h

User wrappers: int 0x80 only, never call kernel APIs.

의도된 의존: L4 public UAPI only

| 시그니처 | 계약 |
|---|---|
| `int32_t toy_getpid(uint32_t *out)` | Returns status and PID via output. |
| `_Noreturn void toy_exit(int32_t code)` | Successful exit never returns. |
| `int32_t toy_yield(void)` | No args packet; EBX=0. |
| `int32_t toy_sleep(uint32_t ticks)` | Sleep ticks. |
| `int32_t toy_get_ticks(uint64_t *out)` | Return wide ticks by output packet. |
| `int32_t toy_spawn(const char *path, uint32_t length, const UapiText *argv, uint32_t argc, uint32_t flags, uint32_t *pid)` | User VA vector of bounded UapiText, max sixteen arguments. |
| `int32_t toy_wait_pid(uint32_t pid, uint32_t mode, int32_t *code)` | Target wait, block or try. |
| `int32_t toy_ps(UapiProcessInfo *entries, uint32_t capacity)` | Returns count or negative UapiError. |
| `int32_t toy_open(const char *path, uint32_t length, uint32_t flags, uint32_t *fd)` | Open or create with permitted flags. |
| `int32_t toy_close(uint32_t fd)` | Close validated descriptor. |
| `int32_t toy_read(uint32_t fd, void *data, uint32_t length)` | Count or negative UapiError. |
| `int32_t toy_write(uint32_t fd, const void *data, uint32_t length)` | Count or negative UapiError. |
| `int32_t toy_create(const char *path, uint32_t length)` | Create file. |
| `int32_t toy_delete(const char *path, uint32_t length)` | Delete nonbusy/nonempty checked target. |
| `int32_t toy_mkdir(const char *path, uint32_t length)` | Create directory. |
| `int32_t toy_listdir(const char *path, uint32_t length, uint32_t start, UapiDirEntry *entries, uint32_t capacity)` | Count or negative UapiError. |
| `int32_t toy_console_clear(void)` | No args packet. |
| `int32_t toy_msg_create(uint32_t *id)` | Return object ID via output. |
| `int32_t toy_msg_send(uint32_t id, const void *data, uint32_t length, uint32_t mode)` | Blocking or try, <=256B. |
| `int32_t toy_msg_receive(uint32_t id, void *data, uint32_t capacity, uint32_t mode)` | Count or negative error. |
| `int32_t toy_msg_destroy(uint32_t id)` | Owner destroys queue. |
| `int32_t toy_shm_create(uint32_t bytes, uint32_t *id)` | Return ID by output. |
| `int32_t toy_shm_attach(uint32_t id, uint32_t *va)` | Return user VA by output, never physical address. |
| `int32_t toy_shm_detach(uint32_t id, uint32_t va)` | Detach own valid mapping. |
| `int32_t toy_shm_destroy(uint32_t id)` | Request destruction; current other attachments remain. |

## user/include/toyos_runtime.h

Freestanding runtime for independent flat programs; standard names but no hosted libc.

의도된 의존: User syscall wrappers only

| 시그니처 | 계약 |
|---|---|
| `void user_heap_init(uint32_t start, uint32_t end)` | Per-process private arena; no kernel heap/lock. |
| `void *malloc(size_t bytes)` | 16B aligned private user allocation, NULL on error after implementation. |
| `void free(void *memory)` | Private heap only; validate bounds and metadata. |
| `size_t strlen(const char *text)` | Bounded by valid caller NUL-terminated input. |
| `void *memcpy(void *dst, const void *src, size_t bytes)` | Valid nonoverlapping user buffers only. |
| `int printf(const char *format, ...)` | Minimal formatting; writes via toy_write, no kernel calls. |

## user/include/toyos_shell.h

Ring3 shell parser/executor; retain separate kernel debug shell.

의도된 의존: L5 runtime and syscall wrappers

| 시그니처 | 계약 |
|---|---|
| `UserShellResult user_shell_init(void)` | Initialize local input/history-free state after startup. |
| `UserShellResult user_shell_execute(const char *line, uint32_t length, int32_t *exit_status)` | Parse entire bounded input: quotes/options/semicolon/foreground/background/&&/||; max sixteen argv. |
| `_Noreturn void user_shell_run(void)` | Read foreground console, execute commands, reap background exit records via syscalls. |


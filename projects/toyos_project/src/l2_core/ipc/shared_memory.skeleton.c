#include "shared_memory.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ShmResult shm_init(void)
{
    /* TODO(SHM): shm_init — Boot: initialize frame bitmap and descriptor storage; zero before publish/reuse. */
    return SHM_NOT_IMPLEMENTED;
}

ShmResult shm_create(ProcessId owner, ByteCount bytes, IpcId *out)
{
    (void)owner;
    (void)bytes;
    (void)out;
    /* TODO(SHM): shm_create — Reserve ceil(bytes/page) zeroed frames and descriptor; commit ID on success. */
    return SHM_NOT_IMPLEMENTED;
}

ShmResult shm_attach(ProcessId pid, AddressSpace *space, IpcId id, VirtAddr *va)
{
    (void)pid;
    (void)space;
    (void)id;
    (void)va;
    /* TODO(SHM): shm_attach — Process; hold object ref, map into shared window; rollback every partial map on failure. */
    return SHM_NOT_IMPLEMENTED;
}

ShmResult shm_detach(ProcessId pid, AddressSpace *space, IpcId id, VirtAddr va)
{
    (void)pid;
    (void)space;
    (void)id;
    (void)va;
    /* TODO(SHM): shm_detach — Validate attachment, unmap+TLB sync before ref decrement and possible recycle. */
    return SHM_NOT_IMPLEMENTED;
}

ShmResult shm_destroy(ProcessId requester, IpcId id)
{
    (void)requester;
    (void)id;
    /* TODO(SHM): shm_destroy — Owner only; pending deletion blocks new attach, existing mappings remain valid. */
    return SHM_NOT_IMPLEMENTED;
}

ShmResult shm_cleanup_process(ProcessId pid, AddressSpace *space)
{
    (void)pid;
    (void)space;
    /* TODO(SHM): shm_cleanup_process — Reaper; mark owned objects pending, detach before space destroyed, retain other live attachments. */
    return SHM_NOT_IMPLEMENTED;
}


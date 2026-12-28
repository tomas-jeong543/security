#include "ipc_service.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

IpcServiceResult ipc_msg_create(ProcessId caller, IpcId *out)
{
    (void)caller;
    (void)out;
    /* TODO(IPC_SERVICE): ipc_msg_create — Current owner, publish initialized queue only. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_msg_send(ProcessId caller, IpcId id, const void *buffer, ByteCount length, ServiceMode mode)
{
    (void)caller;
    (void)id;
    (void)buffer;
    (void)length;
    (void)mode;
    /* TODO(IPC_SERVICE): ipc_msg_send — Snapshot input before block; validate max 256B. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_msg_receive(ProcessId caller, IpcId id, void *buffer, ByteCount capacity, ServiceMode mode, ByteCount *length)
{
    (void)caller;
    (void)id;
    (void)buffer;
    (void)capacity;
    (void)mode;
    (void)length;
    /* TODO(IPC_SERVICE): ipc_msg_receive — Buffer is kernel-owned; bounded; L4 revalidates user copy-out; dequeue only after kernel receive success. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_msg_destroy(ProcessId caller, IpcId id)
{
    (void)caller;
    (void)id;
    /* TODO(IPC_SERVICE): ipc_msg_destroy — Verify owner, mark pending, wake waiters. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_create(ProcessId caller, ByteCount length, IpcId *out)
{
    (void)caller;
    (void)length;
    (void)out;
    /* TODO(IPC_SERVICE): ipc_shm_create — Validate size, zero and publish. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_attach(ProcessId caller, IpcId id, VirtAddr *out)
{
    (void)caller;
    (void)id;
    (void)out;
    /* TODO(IPC_SERVICE): ipc_shm_attach — Valid current address space, return only user VA; rollback partial map. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_detach(ProcessId caller, IpcId id, VirtAddr va)
{
    (void)caller;
    (void)id;
    (void)va;
    /* TODO(IPC_SERVICE): ipc_shm_detach — Validate own attachment and unmap before ref release. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_destroy(ProcessId caller, IpcId id)
{
    (void)caller;
    (void)id;
    /* TODO(IPC_SERVICE): ipc_shm_destroy — Owner request; preserve live other attachments. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_cleanup_process(ProcessId pid)
{
    (void)pid;
    /* TODO(IPC_SERVICE): ipc_cleanup_process — Reaper before paging/PCB free; cleanup owned and borrowed IPC references. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}


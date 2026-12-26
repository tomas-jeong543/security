#include "ipc_service.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

IpcServiceResult ipc_msg_create(ServicePid caller, ServiceIpcId *out)
{
    (void)caller;
    (void)out;
    /* TODO(IPC_SERVICE): ipc_msg_create — Current owner, publish initialized queue only. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_msg_send(ServicePid caller, ServiceIpcId id, const void *buffer, uint32_t length, ServiceMode mode)
{
    (void)caller;
    (void)id;
    (void)buffer;
    (void)length;
    (void)mode;
    /* TODO(IPC_SERVICE): ipc_msg_send — Snapshot input before block; validate max 256B. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_msg_receive(ServicePid caller, ServiceIpcId id, void *buffer, uint32_t capacity, ServiceMode mode, uint32_t *length)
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

IpcServiceResult ipc_msg_destroy(ServicePid caller, ServiceIpcId id)
{
    (void)caller;
    (void)id;
    /* TODO(IPC_SERVICE): ipc_msg_destroy — Verify owner, mark pending, wake waiters. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_create(ServicePid caller, uint32_t length, ServiceIpcId *out)
{
    (void)caller;
    (void)length;
    (void)out;
    /* TODO(IPC_SERVICE): ipc_shm_create — Validate size, zero and publish. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_attach(ServicePid caller, ServiceIpcId id, UserVa *out)
{
    (void)caller;
    (void)id;
    (void)out;
    /* TODO(IPC_SERVICE): ipc_shm_attach — Valid current address space, return only user VA; rollback partial map. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_detach(ServicePid caller, ServiceIpcId id, UserVa va)
{
    (void)caller;
    (void)id;
    (void)va;
    /* TODO(IPC_SERVICE): ipc_shm_detach — Validate own attachment and unmap before ref release. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_shm_destroy(ServicePid caller, ServiceIpcId id)
{
    (void)caller;
    (void)id;
    /* TODO(IPC_SERVICE): ipc_shm_destroy — Owner request; preserve live other attachments. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}

IpcServiceResult ipc_cleanup_process(ServicePid pid)
{
    (void)pid;
    /* TODO(IPC_SERVICE): ipc_cleanup_process — Reaper before paging/PCB free; cleanup owned and borrowed IPC references. */
    return IPC_SERVICE_NOT_IMPLEMENTED;
}


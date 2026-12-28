#ifndef TOYOS_SRC_L3_SERVICES_IPC_SERVICE_H
#define TOYOS_SRC_L3_SERVICES_IPC_SERVICE_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "service_types.h"

/* v0.4 interface candidate (not a runtime implementation). User-facing IPC policy via value IDs; no user pointers, kernel snapshots only.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    IPC_SERVICE_OK = 0,
    IPC_SERVICE_INVALID_ARG = -1,
    IPC_SERVICE_NOT_READY = -2,
    IPC_SERVICE_NOT_FOUND = -3,
    IPC_SERVICE_EXHAUSTED = -4,
    IPC_SERVICE_AGAIN = -5,
    IPC_SERVICE_DESTROYED = -6,
    IPC_SERVICE_PERMISSION = -7,
    IPC_SERVICE_BUFFER_TOO_SMALL = -8,
    IPC_SERVICE_BUSY = -9,
    IPC_SERVICE_MAP_ERROR = -10,
    IPC_SERVICE_NOT_IMPLEMENTED = -127
} IpcServiceResult;

/* Current owner, publish initialized queue only. */
IpcServiceResult ipc_msg_create(ProcessId caller, IpcId *out);
/* Snapshot input before block; validate max 256B. */
IpcServiceResult ipc_msg_send(ProcessId caller, IpcId id, const void *buffer, ByteCount length, ServiceMode mode);
/* Buffer is kernel-owned; bounded; L4 revalidates user copy-out; dequeue only after kernel receive success. */
IpcServiceResult ipc_msg_receive(ProcessId caller, IpcId id, void *buffer, ByteCount capacity, ServiceMode mode, ByteCount *length);
/* Verify owner, mark pending, wake waiters. */
IpcServiceResult ipc_msg_destroy(ProcessId caller, IpcId id);
/* Validate size, zero and publish. */
IpcServiceResult ipc_shm_create(ProcessId caller, ByteCount length, IpcId *out);
/* Valid current address space, return only user VA; rollback partial map. */
IpcServiceResult ipc_shm_attach(ProcessId caller, IpcId id, VirtAddr *out);
/* Validate own attachment and unmap before ref release. */
IpcServiceResult ipc_shm_detach(ProcessId caller, IpcId id, VirtAddr va);
/* Owner request; preserve live other attachments. */
IpcServiceResult ipc_shm_destroy(ProcessId caller, IpcId id);
/* Reaper before paging/PCB free; cleanup owned and borrowed IPC references. */
IpcServiceResult ipc_cleanup_process(ProcessId pid);

#endif

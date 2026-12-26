#ifndef TOYOS_SRC_L2_CORE_IPC_IPC_OBJECTS_H
#define TOYOS_SRC_L2_CORE_IPC_IPC_OBJECTS_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Own IPC slot/generation/lifetime/ref protection, not payload or generic object system.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    IPC_OBJECT_OK = 0,
    IPC_OBJECT_INVALID_ARG = -1,
    IPC_OBJECT_NOT_READY = -2,
    IPC_OBJECT_NOT_FOUND = -3,
    IPC_OBJECT_EXHAUSTED = -4,
    IPC_OBJECT_BUSY = -5,
    IPC_OBJECT_PERMISSION = -6,
    IPC_OBJECT_DESTROYED = -7,
    IPC_OBJECT_NOT_IMPLEMENTED = -127
} IpcObjectResult;

typedef enum { IPC_KIND_MESSAGE=1, IPC_KIND_SHARED=2 } IpcKind;
typedef struct IpcObject IpcObject;
/* Boot: initialize separate MQ/SHM tables. */
IpcObjectResult ipc_objects_init(void);
/* Reserve unpublished slot, validate generation reuse; manager owns record. */
IpcObjectResult ipc_object_reserve(ProcessId owner, IpcKind kind, IpcId *id, IpcObject **out);
/* Complete initialized object becomes discoverable; no partial publication. */
IpcObjectResult ipc_object_publish(IpcObject *object);
/* Roll back unpublished reservation only. */
IpcObjectResult ipc_object_cancel(IpcObject *object);
/* Validate kind/generation/destroy state; retained ref acquired before unlock. */
IpcObjectResult ipc_object_acquire(IpcId id, IpcKind kind, IpcObject **out);
/* Verify owner; block new acquires; wake policy handled by concrete module. */
IpcObjectResult ipc_object_request_destroy(IpcObject *object, ProcessId requester);
/* Release retained ref; final recycle only after concrete teardown, not automatic free. */
IpcObjectResult ipc_object_put(IpcObject *object);
/* Destroy pending, no remaining calls/attachments/payload; release slot. */
IpcObjectResult ipc_object_retire(IpcObject *object);

#endif

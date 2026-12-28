#ifndef TOYOS_SRC_L2_CORE_IPC_SHARED_MEMORY_H
#define TOYOS_SRC_L2_CORE_IPC_SHARED_MEMORY_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). 256KiB frame pool, shared VA window and attachment tracking; no arbitrary physical pointer exposure.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    SHM_OK = 0,
    SHM_INVALID_ARG = -1,
    SHM_NOT_READY = -2,
    SHM_NOT_FOUND = -3,
    SHM_EXHAUSTED = -4,
    SHM_BUSY = -5,
    SHM_DESTROYED = -6,
    SHM_PERMISSION = -7,
    SHM_MAP_ERROR = -8,
    SHM_NOT_IMPLEMENTED = -127
} ShmResult;

/* Boot: initialize frame bitmap and descriptor storage; zero before publish/reuse. */
ShmResult shm_init(void);
/* Reserve ceil(bytes/page) zeroed frames and descriptor; commit ID on success. */
ShmResult shm_create(ProcessId owner, ByteCount bytes, IpcId *out);
/* Process; hold object ref, map into shared window; rollback every partial map on failure. */
ShmResult shm_attach(ProcessId pid, AddressSpace *space, IpcId id, VirtAddr *va);
/* Validate attachment, unmap+TLB sync before ref decrement and possible recycle. */
ShmResult shm_detach(ProcessId pid, AddressSpace *space, IpcId id, VirtAddr va);
/* Owner only; pending deletion blocks new attach, existing mappings remain valid. */
ShmResult shm_destroy(ProcessId requester, IpcId id);
/* Reaper; mark owned objects pending, detach before space destroyed, retain other live attachments. */
ShmResult shm_cleanup_process(ProcessId pid, AddressSpace *space);

#endif

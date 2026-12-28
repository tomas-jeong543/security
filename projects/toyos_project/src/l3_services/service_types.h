#ifndef TOYOS_SRC_L3_SERVICES_SERVICE_TYPES_H
#define TOYOS_SRC_L3_SERVICES_SERVICE_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"

/* Service-facing value types. L4 receives no kernel object/physical pointer. */
typedef struct { ProcessId pid, parent; uint32_t state, base_priority, effective_priority; TickCount cpu_ticks, ready_ticks; uint64_t switches; } ServiceProcessInfo;
typedef struct { ByteCount size; uint32_t kind; char name[32]; } ServiceDirEntry;
typedef struct { ByteCount size; uint32_t kind; } ServiceFileInfo;
typedef enum { SERVICE_BLOCKING, SERVICE_NONBLOCKING } ServiceMode;

#endif

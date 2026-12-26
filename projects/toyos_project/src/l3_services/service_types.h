#ifndef TOYOS_SRC_L3_SERVICES_SERVICE_TYPES_H
#define TOYOS_SRC_L3_SERVICES_SERVICE_TYPES_H

#include <stdint.h>
#include <stddef.h>

/* Service-facing value types. L4 receives no kernel object/physical pointer. */
typedef uint32_t ServicePid;
typedef uint32_t ServiceFd;
typedef uint32_t ServiceIpcId;
typedef uint32_t UserVa;
typedef struct { ServicePid pid, parent; uint32_t state, base_priority, effective_priority; uint64_t cpu_ticks, ready_ticks, switches; } ServiceProcessInfo;
typedef struct { uint32_t size; uint32_t kind; char name[32]; } ServiceDirEntry;
typedef struct { uint32_t size, kind; } ServiceFileInfo;
typedef enum { SERVICE_BLOCKING, SERVICE_NONBLOCKING } ServiceMode;

#endif

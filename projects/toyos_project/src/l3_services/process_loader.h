#ifndef TOYOS_SRC_L3_SERVICES_PROCESS_LOADER_H
#define TOYOS_SRC_L3_SERVICES_PROCESS_LOADER_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "service_types.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Load independent flat user binary from FS Service; prepare app arena, mappings, stack and entry but do not publish PID.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    LOADER_OK = 0,
    LOADER_INVALID_ARG = -1,
    LOADER_NOT_READY = -2,
    LOADER_NOT_FOUND = -3,
    LOADER_MALFORMED = -4,
    LOADER_TOO_LARGE = -5,
    LOADER_EXHAUSTED = -6,
    LOADER_IO_ERROR = -7,
    LOADER_MAP_ERROR = -8,
    LOADER_NOT_IMPLEMENTED = -127
} LoaderResult;

/* Borrowed target resources prepared by Process Service; no ownership transfer. */
typedef struct { AddressSpace *space; PhysAddr arena; VirtAddr kernel_stack_top; } LoaderTarget;
typedef struct { VirtAddr entry, initial_user_sp, heap_start, heap_end; } LoaderImage;

/* Kernel snapshots only; validate header/ranges, argc<=16, prepare BSS/stack/heap; rollback partial mappings before returning failure. */
LoaderResult loader_prepare(ProcessId caller, const char *path, ByteCount path_length, const char *const *argv, EntryCount argc, LoaderTarget *target, LoaderImage *out);
/* Spawn rollback or reaper only; target inactive; retire prepared mappings, no PCB mutation. */
LoaderResult loader_discard(LoaderTarget *target);

#endif

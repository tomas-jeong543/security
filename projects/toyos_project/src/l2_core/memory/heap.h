#ifndef TOYOS_SRC_L2_CORE_MEMORY_HEAP_H
#define TOYOS_SRC_L2_CORE_MEMORY_HEAP_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"

/* v0.4 interface candidate (not a runtime implementation). Kernel allocator over fixed 1MiB arena; 16-byte alignment; private block state.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    HEAP_OK = 0,
    HEAP_INVALID_ARG = -1,
    HEAP_NOT_READY = -2,
    HEAP_EXHAUSTED = -3,
    HEAP_CORRUPT = -4,
    HEAP_DOUBLE_FREE = -5,
    HEAP_NOT_IMPLEMENTED = -127
} HeapResult;

/* Boot; initialize kernel arena and global lock before first allocation. */
HeapResult heap_init(void);
/* Process or boot when ready; returned owned block, 16B aligned; no output on failure. */
HeapResult kmalloc(ByteCount bytes, void **out);
/* Process/boot; validate bounds/header/double free; ownership ends on success. */
HeapResult kfree(void *memory);

#endif

#ifndef TOYOS_SRC_L2_CORE_STORAGE_INODE_H
#define TOYOS_SRC_L2_CORE_STORAGE_INODE_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Own inode slots/bitmap and records, provide value snapshots; raw disk layout deferred.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    INODE_OK = 0,
    INODE_INVALID_ARG = -1,
    INODE_NOT_READY = -2,
    INODE_NOT_FOUND = -3,
    INODE_EXHAUSTED = -4,
    INODE_BUSY = -5,
    INODE_IO_ERROR = -6,
    INODE_CORRUPT = -7,
    INODE_NOT_IMPLEMENTED = -127
} InodeResult;

typedef enum { INODE_REGULAR=1, INODE_DIRECTORY=2 } InodeKind;
typedef struct { InodeId id; InodeKind kind; ByteCount size; BlockId tree_root; } InodeInfo;
/* Mount, validate format and initialize 64-slot inode manager. */
InodeResult inode_init(void);
/* Process; reserve unpublished inode under internal metadata lock. */
InodeResult inode_reserve(InodeKind kind, InodeId *out);
/* Protected snapshot; not an ownership reference. */
InodeResult inode_snapshot(InodeId id, InodeInfo *out);
/* Commit prepared record, enforce owned identity/type/ranges and ordering; no direct fields. */
InodeResult inode_publish(InodeId id, const InodeInfo *record);
/* No directory/open/tree references; after links/root durably removed. */
InodeResult inode_reclaim(InodeId id);

#endif

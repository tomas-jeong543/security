#ifndef TOYOS_SRC_L2_CORE_STORAGE_DIRECTORY_H
#define TOYOS_SRC_L2_CORE_STORAGE_DIRECTORY_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Directory name-to-inode mapping; composed by FsCore, no raw dir record exposure.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    DIR_OK = 0,
    DIR_INVALID_ARG = -1,
    DIR_NOT_FOUND = -2,
    DIR_EXISTS = -3,
    DIR_NOT_EMPTY = -4,
    DIR_EXHAUSTED = -5,
    DIR_IO_ERROR = -6,
    DIR_CORRUPT = -7,
    DIR_NOT_IMPLEMENTED = -127
} DirResult;

typedef struct { InodeId id; ByteCount size; uint8_t kind; char name[32]; } DirEntry;
/* Borrow bounded component, validate 1..31B; no path separator or duplicate. */
DirResult dir_lookup(InodeId directory, const char *name, ByteCount length, InodeId *out);
/* FsCore operation under directory/inode ordering; ensure uniqueness, durably publish after child prepared. */
DirResult dir_insert(InodeId directory, const char *name, ByteCount length, InodeId child);
/* Remove reference durably before inode/block reclaim. */
DirResult dir_remove(InodeId directory, const char *name, ByteCount length, InodeId *removed);
/* Copy bounded value entries while protected; no record pointer returned. */
DirResult dir_list(InodeId directory, uint32_t start, DirEntry *out, EntryCount capacity, EntryCount *count);
/* Protected emptiness check for deletion; do not count logical dot entries. */
DirResult dir_is_empty(InodeId directory, uint8_t *out);

#endif

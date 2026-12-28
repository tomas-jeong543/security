#ifndef TOYOS_SRC_L2_CORE_STORAGE_FS_CORE_H
#define TOYOS_SRC_L2_CORE_STORAGE_FS_CORE_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/storage/inode.h"
#include "l2_core/storage/directory.h"

/* v0.4 interface candidate (not a runtime implementation). Compose inode/directory/B+ Tree/block operations with ordered file/metadata locks; no FD or upper policy.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    FS_CORE_OK = 0,
    FS_CORE_INVALID_ARG = -1,
    FS_CORE_NOT_READY = -2,
    FS_CORE_NOT_FOUND = -3,
    FS_CORE_EXISTS = -4,
    FS_CORE_BUSY = -5,
    FS_CORE_NOT_EMPTY = -6,
    FS_CORE_EXHAUSTED = -7,
    FS_CORE_READ_ONLY = -8,
    FS_CORE_IO_ERROR = -9,
    FS_CORE_CORRUPT = -10,
    FS_CORE_PARTIAL = -11,
    FS_CORE_NOT_IMPLEMENTED = -127
} FsCoreResult;

typedef struct FsOpenFile FsOpenFile;
/* Boot: validate superblock, scan refs/bitmap, limited recovery; RO or refuse ambiguous damage; never autoformat. */
FsCoreResult fs_core_mount(void);
/* Bounded root-relative/absolute path resolution, no escape above root. */
FsCoreResult fs_core_lookup(const char *path, ByteCount length, InodeId *out);
/* Prepare inode/data, publish dir entry last; rollback before commit. */
FsCoreResult fs_core_create(const char *path, ByteCount length, uint8_t directory, InodeId *out);
/* Refuse open/nonempty object; remove reference durably before reclaim. */
FsCoreResult fs_core_delete(const char *path, ByteCount length);
/* Retain validated inode reference; prevents delete; opaque file reference. */
FsCoreResult fs_core_open_ref(InodeId id, FsOpenFile **out);
/* Consume caller-owned reference, not inode deletion. */
FsCoreResult fs_core_close_ref(FsOpenFile *file);
/* Process; partial count valid only on explicitly partial result. */
FsCoreResult fs_core_read(FsOpenFile *file, ByteOffset offset, void *buffer, ByteCount capacity, ByteCount *done);
/* Append EOF acquired under file lock; return actual end and count; partial disk writes possible. */
FsCoreResult fs_core_write(FsOpenFile *file, ByteOffset offset, uint8_t append, const void *buffer, ByteCount length, ByteCount *done, ByteOffset *end);
/* Value snapshot. */
FsCoreResult fs_core_stat(InodeId id, InodeInfo *out);
/* Copy entries with type/size/name. */
FsCoreResult fs_core_list(InodeId directory, uint32_t start, DirEntry *out, EntryCount capacity, EntryCount *count);

#endif

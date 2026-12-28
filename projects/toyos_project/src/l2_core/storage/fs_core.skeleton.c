#include "fs_core.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

FsCoreResult fs_core_mount(void)
{
    /* TODO(FS_CORE): fs_core_mount — Boot: validate superblock, scan refs/bitmap, limited recovery; RO or refuse ambiguous damage; never autoformat. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_lookup(const char *path, ByteCount length, InodeId *out)
{
    (void)path;
    (void)length;
    (void)out;
    /* TODO(FS_CORE): fs_core_lookup — Bounded root-relative/absolute path resolution, no escape above root. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_create(const char *path, ByteCount length, uint8_t directory, InodeId *out)
{
    (void)path;
    (void)length;
    (void)directory;
    (void)out;
    /* TODO(FS_CORE): fs_core_create — Prepare inode/data, publish dir entry last; rollback before commit. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_delete(const char *path, ByteCount length)
{
    (void)path;
    (void)length;
    /* TODO(FS_CORE): fs_core_delete — Refuse open/nonempty object; remove reference durably before reclaim. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_open_ref(InodeId id, FsOpenFile **out)
{
    (void)id;
    (void)out;
    /* TODO(FS_CORE): fs_core_open_ref — Retain validated inode reference; prevents delete; opaque file reference. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_close_ref(FsOpenFile *file)
{
    (void)file;
    /* TODO(FS_CORE): fs_core_close_ref — Consume caller-owned reference, not inode deletion. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_read(FsOpenFile *file, ByteOffset offset, void *buffer, ByteCount capacity, ByteCount *done)
{
    (void)file;
    (void)offset;
    (void)buffer;
    (void)capacity;
    (void)done;
    /* TODO(FS_CORE): fs_core_read — Process; partial count valid only on explicitly partial result. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_write(FsOpenFile *file, ByteOffset offset, uint8_t append, const void *buffer, ByteCount length, ByteCount *done, ByteOffset *end)
{
    (void)file;
    (void)offset;
    (void)append;
    (void)buffer;
    (void)length;
    (void)done;
    (void)end;
    /* TODO(FS_CORE): fs_core_write — Append EOF acquired under file lock; return actual end and count; partial disk writes possible. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_stat(InodeId id, InodeInfo *out)
{
    (void)id;
    (void)out;
    /* TODO(FS_CORE): fs_core_stat — Value snapshot. */
    return FS_CORE_NOT_IMPLEMENTED;
}

FsCoreResult fs_core_list(InodeId directory, uint32_t start, DirEntry *out, EntryCount capacity, EntryCount *count)
{
    (void)directory;
    (void)start;
    (void)out;
    (void)capacity;
    (void)count;
    /* TODO(FS_CORE): fs_core_list — Copy entries with type/size/name. */
    return FS_CORE_NOT_IMPLEMENTED;
}


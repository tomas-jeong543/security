#include "directory.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

DirResult dir_lookup(InodeId directory, const char *name, ByteCount length, InodeId *out)
{
    (void)directory;
    (void)name;
    (void)length;
    (void)out;
    /* TODO(DIR): dir_lookup — Borrow bounded component, validate 1..31B; no path separator or duplicate. */
    return DIR_NOT_IMPLEMENTED;
}

DirResult dir_insert(InodeId directory, const char *name, ByteCount length, InodeId child)
{
    (void)directory;
    (void)name;
    (void)length;
    (void)child;
    /* TODO(DIR): dir_insert — FsCore operation under directory/inode ordering; ensure uniqueness, durably publish after child prepared. */
    return DIR_NOT_IMPLEMENTED;
}

DirResult dir_remove(InodeId directory, const char *name, ByteCount length, InodeId *removed)
{
    (void)directory;
    (void)name;
    (void)length;
    (void)removed;
    /* TODO(DIR): dir_remove — Remove reference durably before inode/block reclaim. */
    return DIR_NOT_IMPLEMENTED;
}

DirResult dir_list(InodeId directory, uint32_t start, DirEntry *out, EntryCount capacity, EntryCount *count)
{
    (void)directory;
    (void)start;
    (void)out;
    (void)capacity;
    (void)count;
    /* TODO(DIR): dir_list — Copy bounded value entries while protected; no record pointer returned. */
    return DIR_NOT_IMPLEMENTED;
}

DirResult dir_is_empty(InodeId directory, uint8_t *out)
{
    (void)directory;
    (void)out;
    /* TODO(DIR): dir_is_empty — Protected emptiness check for deletion; do not count logical dot entries. */
    return DIR_NOT_IMPLEMENTED;
}


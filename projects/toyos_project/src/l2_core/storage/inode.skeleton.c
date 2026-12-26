#include "inode.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

InodeResult inode_init(void)
{
    /* TODO(INODE): inode_init — Mount, validate format and initialize 64-slot inode manager. */
    return INODE_NOT_IMPLEMENTED;
}

InodeResult inode_reserve(InodeKind kind, InodeId *out)
{
    (void)kind;
    (void)out;
    /* TODO(INODE): inode_reserve — Process; reserve unpublished inode under internal metadata lock. */
    return INODE_NOT_IMPLEMENTED;
}

InodeResult inode_snapshot(InodeId id, InodeInfo *out)
{
    (void)id;
    (void)out;
    /* TODO(INODE): inode_snapshot — Protected snapshot; not an ownership reference. */
    return INODE_NOT_IMPLEMENTED;
}

InodeResult inode_publish(InodeId id, const InodeInfo *record)
{
    (void)id;
    (void)record;
    /* TODO(INODE): inode_publish — Commit prepared record, enforce owned identity/type/ranges and ordering; no direct fields. */
    return INODE_NOT_IMPLEMENTED;
}

InodeResult inode_reclaim(InodeId id)
{
    (void)id;
    /* TODO(INODE): inode_reclaim — No directory/open/tree references; after links/root durably removed. */
    return INODE_NOT_IMPLEMENTED;
}


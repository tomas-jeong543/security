#include "fd.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

FdResult fd_table_create(ProcessId pid)
{
    (void)pid;
    /* TODO(FD): fd_table_create — Spawn: reserve table (16 FD) with 0/1/2 console; no PID publication. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_table_destroy(ProcessId pid)
{
    (void)pid;
    /* TODO(FD): fd_table_destroy — Reaper: close all open file refs before PCB release. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_open(ProcessId pid, InodeId inode, uint32_t flags, FileDescriptor *out)
{
    (void)pid;
    (void)inode;
    (void)flags;
    (void)out;
    /* TODO(FD): fd_open — Validate flags, retain file ref, commit lowest free slot. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_close(ProcessId pid, FileDescriptor fd)
{
    (void)pid;
    (void)fd;
    /* TODO(FD): fd_close — Validate PID+descriptor; release file ref, consume descriptor; reserved console policy fixed. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_kind(ProcessId pid, FileDescriptor fd, FdKind *out)
{
    (void)pid;
    (void)fd;
    (void)out;
    /* TODO(FD): fd_kind — Validate live table/slot; value snapshot only, actual I/O revalidates. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_read(ProcessId pid, FileDescriptor fd, void *buffer, ByteCount capacity, ByteCount *done)
{
    (void)pid;
    (void)fd;
    (void)buffer;
    (void)capacity;
    (void)done;
    /* TODO(FD): fd_read — File FD only; update offset by actual transferred bytes while serialized. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_write(ProcessId pid, FileDescriptor fd, const void *buffer, ByteCount length, ByteCount *done)
{
    (void)pid;
    (void)fd;
    (void)buffer;
    (void)length;
    (void)done;
    /* TODO(FD): fd_write — File FD only; append atomic at EOF; update offset by actual result. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_seek(ProcessId pid, FileDescriptor fd, SeekDelta offset, uint8_t whence, ByteOffset *position)
{
    (void)pid;
    (void)fd;
    (void)offset;
    (void)whence;
    (void)position;
    /* TODO(FD): fd_seek — File FD only; validate range and overflow; no data modification. */
    return FD_NOT_IMPLEMENTED;
}

FdResult fd_stat(ProcessId pid, FileDescriptor fd, InodeInfo *out)
{
    (void)pid;
    (void)fd;
    (void)out;
    /* TODO(FD): fd_stat — File FD only; copy metadata snapshot. */
    return FD_NOT_IMPLEMENTED;
}


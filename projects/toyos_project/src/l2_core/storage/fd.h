#ifndef TOYOS_SRC_L2_CORE_STORAGE_FD_H
#define TOYOS_SRC_L2_CORE_STORAGE_FD_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/storage/inode.h"

/* v0.4 interface candidate (not a runtime implementation). Own per-process descriptor/open-file state and serialized offset; no direct PCB-field or console policy access.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    FD_OK = 0,
    FD_INVALID_ARG = -1,
    FD_NOT_READY = -2,
    FD_NOT_FOUND = -3,
    FD_EXHAUSTED = -4,
    FD_BUSY = -5,
    FD_IO_ERROR = -6,
    FD_PARTIAL = -7,
    FD_PERMISSION = -8,
    FD_NOT_IMPLEMENTED = -127
} FdResult;

typedef enum { FD_FILE, FD_CONSOLE_IN, FD_CONSOLE_OUT, FD_CONSOLE_ERR } FdKind;
/* Spawn: reserve table (16 FD) with 0/1/2 console; no PID publication. */
FdResult fd_table_create(ProcessId pid);
/* Reaper: close all open file refs before PCB release. */
FdResult fd_table_destroy(ProcessId pid);
/* Validate flags, retain file ref, commit lowest free slot. */
FdResult fd_open(ProcessId pid, InodeId inode, uint32_t flags, FileDescriptor *out);
/* Validate PID+descriptor; release file ref, consume descriptor; reserved console policy fixed. */
FdResult fd_close(ProcessId pid, FileDescriptor fd);
/* Validate live table/slot; value snapshot only, actual I/O revalidates. */
FdResult fd_kind(ProcessId pid, FileDescriptor fd, FdKind *out);
/* File FD only; update offset by actual transferred bytes while serialized. */
FdResult fd_read(ProcessId pid, FileDescriptor fd, void *buffer, ByteCount capacity, ByteCount *done);
/* File FD only; append atomic at EOF; update offset by actual result. */
FdResult fd_write(ProcessId pid, FileDescriptor fd, const void *buffer, ByteCount length, ByteCount *done);
/* File FD only; validate range and overflow; no data modification. */
FdResult fd_seek(ProcessId pid, FileDescriptor fd, SeekDelta offset, uint8_t whence, ByteOffset *position);
/* File FD only; copy metadata snapshot. */
FdResult fd_stat(ProcessId pid, FileDescriptor fd, InodeInfo *out);

#endif

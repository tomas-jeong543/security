#ifndef TOYOS_SRC_L3_SERVICES_FS_SERVICE_H
#define TOYOS_SRC_L3_SERVICES_FS_SERVICE_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "service_types.h"

/* v0.4 interface candidate (not a runtime implementation). File/console descriptor service, path and access policy, copy and length contracts; buffers are kernel snapshots.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    FS_OK = 0,
    FS_INVALID_ARG = -1,
    FS_NOT_READY = -2,
    FS_NOT_FOUND = -3,
    FS_EXISTS = -4,
    FS_EXHAUSTED = -5,
    FS_BUSY = -6,
    FS_NOT_EMPTY = -7,
    FS_PERMISSION = -8,
    FS_NOT_FOREGROUND = -9,
    FS_READ_ONLY = -10,
    FS_IO_ERROR = -11,
    FS_CORRUPT = -12,
    FS_PARTIAL = -13,
    FS_NOT_IMPLEMENTED = -127
} FsResult;

typedef struct FsImageReader FsImageReader;
/* Boot: mount separate FS; no autoformat; return read-only or failure according to Core result. */
FsResult fs_mount(void);
/* Process; bounded path, validate output permissions. */
FsResult fs_create(ProcessId caller, const char *path, ByteCount length);
/* Process; create directory atomically or fail. */
FsResult fs_mkdir(ProcessId caller, const char *path, ByteCount length);
/* Process; reject open/nonempty objects. */
FsResult fs_delete(ProcessId caller, const char *path, ByteCount length);
/* Process; optional create flag; validate FD/mode before publication. */
FsResult fs_open(ProcessId caller, const char *path, ByteCount length, uint32_t flags, FileDescriptor *out);
/* Process; validate descriptor ownership, release retained file. */
FsResult fs_close(ProcessId caller, FileDescriptor fd);
/* Dispatch validated console/file FD; partial count only on partial result. */
FsResult fs_read(ProcessId caller, FileDescriptor fd, void *kernel_buffer, ByteCount capacity, ByteCount *done);
/* Validated file or console; append flag honored by Core; partial count reported. */
FsResult fs_write(ProcessId caller, FileDescriptor fd, const void *kernel_buffer, ByteCount length, ByteCount *done);
/* Kernel/internal service, not mandatory syscall. */
FsResult fs_seek(ProcessId caller, FileDescriptor fd, SeekDelta offset, uint8_t whence, ByteOffset *position);
/* Copy value metadata; no raw inode. */
FsResult fs_stat(ProcessId caller, const char *path, ByteCount length, ServiceFileInfo *out);
/* Bounded metadata value copy to kernel buffer. */
FsResult fs_listdir(ProcessId caller, const char *path, ByteCount length, uint32_t start, ServiceDirEntry *out, EntryCount capacity, EntryCount *count);
/* Reaper; release all FD references before PCB. */
FsResult fs_cleanup_process(ProcessId pid);
/* Loader-only trusted kernel read handle, no user FD consumed; retain inode and reject directories. */
FsResult fs_image_open(const char *path, ByteCount length, FsImageReader **out);
/* Loader-only; validated kernel buffer, no user FD or caller PID dependency. */
FsResult fs_image_read(FsImageReader *reader, ByteOffset offset, void *buffer, ByteCount capacity, ByteCount *done);
/* Loader-only; release reference on every success/failure path. */
FsResult fs_image_close(FsImageReader *reader);

#endif

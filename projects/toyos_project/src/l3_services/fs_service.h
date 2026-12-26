#ifndef TOYOS_SRC_L3_SERVICES_FS_SERVICE_H
#define TOYOS_SRC_L3_SERVICES_FS_SERVICE_H

#include <stdint.h>
#include <stddef.h>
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
FsResult fs_create(ServicePid caller, const char *path, uint32_t length);
/* Process; create directory atomically or fail. */
FsResult fs_mkdir(ServicePid caller, const char *path, uint32_t length);
/* Process; reject open/nonempty objects. */
FsResult fs_delete(ServicePid caller, const char *path, uint32_t length);
/* Process; optional create flag; validate FD/mode before publication. */
FsResult fs_open(ServicePid caller, const char *path, uint32_t length, uint32_t flags, ServiceFd *out);
/* Process; validate descriptor ownership, release retained file. */
FsResult fs_close(ServicePid caller, ServiceFd fd);
/* Dispatch validated console/file FD; partial count only on partial result. */
FsResult fs_read(ServicePid caller, ServiceFd fd, void *kernel_buffer, uint32_t capacity, uint32_t *done);
/* Validated file or console; append flag honored by Core; partial count reported. */
FsResult fs_write(ServicePid caller, ServiceFd fd, const void *kernel_buffer, uint32_t length, uint32_t *done);
/* Kernel/internal service, not mandatory syscall. */
FsResult fs_seek(ServicePid caller, ServiceFd fd, int32_t offset, uint8_t whence, uint32_t *position);
/* Copy value metadata; no raw inode. */
FsResult fs_stat(ServicePid caller, const char *path, uint32_t length, ServiceFileInfo *out);
/* Bounded metadata value copy to kernel buffer. */
FsResult fs_listdir(ServicePid caller, const char *path, uint32_t length, uint32_t start, ServiceDirEntry *out, uint32_t capacity, uint32_t *count);
/* Reaper; release all FD references before PCB. */
FsResult fs_cleanup_process(ServicePid pid);
/* Loader-only trusted kernel read handle, no user FD consumed; retain inode and reject directories. */
FsResult fs_image_open(const char *path, uint32_t length, FsImageReader **out);
/* Loader-only; validated kernel buffer, no user FD or caller PID dependency. */
FsResult fs_image_read(FsImageReader *reader, uint32_t offset, void *buffer, uint32_t capacity, uint32_t *done);
/* Loader-only; release reference on every success/failure path. */
FsResult fs_image_close(FsImageReader *reader);

#endif

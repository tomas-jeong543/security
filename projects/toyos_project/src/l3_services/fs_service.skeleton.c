#include "fs_service.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

FsResult fs_mount(void)
{
    /* TODO(FS): fs_mount — Boot: mount separate FS; no autoformat; return read-only or failure according to Core result. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_create(ServicePid caller, const char *path, uint32_t length)
{
    (void)caller;
    (void)path;
    (void)length;
    /* TODO(FS): fs_create — Process; bounded path, validate output permissions. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_mkdir(ServicePid caller, const char *path, uint32_t length)
{
    (void)caller;
    (void)path;
    (void)length;
    /* TODO(FS): fs_mkdir — Process; create directory atomically or fail. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_delete(ServicePid caller, const char *path, uint32_t length)
{
    (void)caller;
    (void)path;
    (void)length;
    /* TODO(FS): fs_delete — Process; reject open/nonempty objects. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_open(ServicePid caller, const char *path, uint32_t length, uint32_t flags, ServiceFd *out)
{
    (void)caller;
    (void)path;
    (void)length;
    (void)flags;
    (void)out;
    /* TODO(FS): fs_open — Process; optional create flag; validate FD/mode before publication. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_close(ServicePid caller, ServiceFd fd)
{
    (void)caller;
    (void)fd;
    /* TODO(FS): fs_close — Process; validate descriptor ownership, release retained file. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_read(ServicePid caller, ServiceFd fd, void *kernel_buffer, uint32_t capacity, uint32_t *done)
{
    (void)caller;
    (void)fd;
    (void)kernel_buffer;
    (void)capacity;
    (void)done;
    /* TODO(FS): fs_read — Dispatch validated console/file FD; partial count only on partial result. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_write(ServicePid caller, ServiceFd fd, const void *kernel_buffer, uint32_t length, uint32_t *done)
{
    (void)caller;
    (void)fd;
    (void)kernel_buffer;
    (void)length;
    (void)done;
    /* TODO(FS): fs_write — Validated file or console; append flag honored by Core; partial count reported. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_seek(ServicePid caller, ServiceFd fd, int32_t offset, uint8_t whence, uint32_t *position)
{
    (void)caller;
    (void)fd;
    (void)offset;
    (void)whence;
    (void)position;
    /* TODO(FS): fs_seek — Kernel/internal service, not mandatory syscall. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_stat(ServicePid caller, const char *path, uint32_t length, ServiceFileInfo *out)
{
    (void)caller;
    (void)path;
    (void)length;
    (void)out;
    /* TODO(FS): fs_stat — Copy value metadata; no raw inode. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_listdir(ServicePid caller, const char *path, uint32_t length, uint32_t start, ServiceDirEntry *out, uint32_t capacity, uint32_t *count)
{
    (void)caller;
    (void)path;
    (void)length;
    (void)start;
    (void)out;
    (void)capacity;
    (void)count;
    /* TODO(FS): fs_listdir — Bounded metadata value copy to kernel buffer. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_cleanup_process(ServicePid pid)
{
    (void)pid;
    /* TODO(FS): fs_cleanup_process — Reaper; release all FD references before PCB. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_image_open(const char *path, uint32_t length, FsImageReader **out)
{
    (void)path;
    (void)length;
    (void)out;
    /* TODO(FS): fs_image_open — Loader-only trusted kernel read handle, no user FD consumed; retain inode and reject directories. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_image_read(FsImageReader *reader, uint32_t offset, void *buffer, uint32_t capacity, uint32_t *done)
{
    (void)reader;
    (void)offset;
    (void)buffer;
    (void)capacity;
    (void)done;
    /* TODO(FS): fs_image_read — Loader-only; validated kernel buffer, no user FD or caller PID dependency. */
    return FS_NOT_IMPLEMENTED;
}

FsResult fs_image_close(FsImageReader *reader)
{
    (void)reader;
    /* TODO(FS): fs_image_close — Loader-only; release reference on every success/failure path. */
    return FS_NOT_IMPLEMENTED;
}


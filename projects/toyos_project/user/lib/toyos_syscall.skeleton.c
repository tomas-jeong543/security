#include "toyos_syscall.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

int32_t toy_getpid(uint32_t *out)
{
    (void)out;
    /* TODO(DIRECT): toy_getpid — Returns status and PID via output. */
    return UAPI_E_NOSYS;
}

_Noreturn void toy_exit(int32_t code)
{
    (void)code;
    /* TODO(DIRECT): toy_exit — Successful exit never returns. */
    __builtin_trap();
}

int32_t toy_yield(void)
{
    /* TODO(DIRECT): toy_yield — No args packet; EBX=0. */
    return UAPI_E_NOSYS;
}

int32_t toy_sleep(uint32_t ticks)
{
    (void)ticks;
    /* TODO(DIRECT): toy_sleep — Sleep ticks. */
    return UAPI_E_NOSYS;
}

int32_t toy_get_ticks(uint64_t *out)
{
    (void)out;
    /* TODO(DIRECT): toy_get_ticks — Return wide ticks by output packet. */
    return UAPI_E_NOSYS;
}

int32_t toy_spawn(const char *path, uint32_t length, const UapiText *argv, uint32_t argc, uint32_t flags, uint32_t *pid)
{
    (void)path;
    (void)length;
    (void)argv;
    (void)argc;
    (void)flags;
    (void)pid;
    /* TODO(DIRECT): toy_spawn — User VA vector of bounded UapiText, max sixteen arguments. */
    return UAPI_E_NOSYS;
}

int32_t toy_wait_pid(uint32_t pid, uint32_t mode, int32_t *code)
{
    (void)pid;
    (void)mode;
    (void)code;
    /* TODO(DIRECT): toy_wait_pid — Target wait, block or try. */
    return UAPI_E_NOSYS;
}

int32_t toy_ps(UapiProcessInfo *entries, uint32_t capacity)
{
    (void)entries;
    (void)capacity;
    /* TODO(DIRECT): toy_ps — Returns count or negative UapiError. */
    return UAPI_E_NOSYS;
}

int32_t toy_open(const char *path, uint32_t length, uint32_t flags, uint32_t *fd)
{
    (void)path;
    (void)length;
    (void)flags;
    (void)fd;
    /* TODO(DIRECT): toy_open — Open or create with permitted flags. */
    return UAPI_E_NOSYS;
}

int32_t toy_close(uint32_t fd)
{
    (void)fd;
    /* TODO(DIRECT): toy_close — Close validated descriptor. */
    return UAPI_E_NOSYS;
}

int32_t toy_read(uint32_t fd, void *data, uint32_t length)
{
    (void)fd;
    (void)data;
    (void)length;
    /* TODO(DIRECT): toy_read — Count or negative UapiError. */
    return UAPI_E_NOSYS;
}

int32_t toy_write(uint32_t fd, const void *data, uint32_t length)
{
    (void)fd;
    (void)data;
    (void)length;
    /* TODO(DIRECT): toy_write — Count or negative UapiError. */
    return UAPI_E_NOSYS;
}

int32_t toy_create(const char *path, uint32_t length)
{
    (void)path;
    (void)length;
    /* TODO(DIRECT): toy_create — Create file. */
    return UAPI_E_NOSYS;
}

int32_t toy_delete(const char *path, uint32_t length)
{
    (void)path;
    (void)length;
    /* TODO(DIRECT): toy_delete — Delete nonbusy/nonempty checked target. */
    return UAPI_E_NOSYS;
}

int32_t toy_mkdir(const char *path, uint32_t length)
{
    (void)path;
    (void)length;
    /* TODO(DIRECT): toy_mkdir — Create directory. */
    return UAPI_E_NOSYS;
}

int32_t toy_listdir(const char *path, uint32_t length, uint32_t start, UapiDirEntry *entries, uint32_t capacity)
{
    (void)path;
    (void)length;
    (void)start;
    (void)entries;
    (void)capacity;
    /* TODO(DIRECT): toy_listdir — Count or negative UapiError. */
    return UAPI_E_NOSYS;
}

int32_t toy_console_clear(void)
{
    /* TODO(DIRECT): toy_console_clear — No args packet. */
    return UAPI_E_NOSYS;
}

int32_t toy_msg_create(uint32_t *id)
{
    (void)id;
    /* TODO(DIRECT): toy_msg_create — Return object ID via output. */
    return UAPI_E_NOSYS;
}

int32_t toy_msg_send(uint32_t id, const void *data, uint32_t length, uint32_t mode)
{
    (void)id;
    (void)data;
    (void)length;
    (void)mode;
    /* TODO(DIRECT): toy_msg_send — Blocking or try, <=256B. */
    return UAPI_E_NOSYS;
}

int32_t toy_msg_receive(uint32_t id, void *data, uint32_t capacity, uint32_t mode)
{
    (void)id;
    (void)data;
    (void)capacity;
    (void)mode;
    /* TODO(DIRECT): toy_msg_receive — Count or negative error. */
    return UAPI_E_NOSYS;
}

int32_t toy_msg_destroy(uint32_t id)
{
    (void)id;
    /* TODO(DIRECT): toy_msg_destroy — Owner destroys queue. */
    return UAPI_E_NOSYS;
}

int32_t toy_shm_create(uint32_t bytes, uint32_t *id)
{
    (void)bytes;
    (void)id;
    /* TODO(DIRECT): toy_shm_create — Return ID by output. */
    return UAPI_E_NOSYS;
}

int32_t toy_shm_attach(uint32_t id, uint32_t *va)
{
    (void)id;
    (void)va;
    /* TODO(DIRECT): toy_shm_attach — Return user VA by output, never physical address. */
    return UAPI_E_NOSYS;
}

int32_t toy_shm_detach(uint32_t id, uint32_t va)
{
    (void)id;
    (void)va;
    /* TODO(DIRECT): toy_shm_detach — Detach own valid mapping. */
    return UAPI_E_NOSYS;
}

int32_t toy_shm_destroy(uint32_t id)
{
    (void)id;
    /* TODO(DIRECT): toy_shm_destroy — Request destruction; current other attachments remain. */
    return UAPI_E_NOSYS;
}


#ifndef TOYOS_USER_INCLUDE_TOYOS_SYSCALL_H
#define TOYOS_USER_INCLUDE_TOYOS_SYSCALL_H

#include <stdint.h>
#include <stddef.h>
#include "l4_syscall/uapi.h"

/* v0.4 interface candidate (not a runtime implementation). User wrappers: int 0x80 only, never call kernel APIs.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Returns status and PID via output. */
int32_t toy_getpid(uint32_t *out);
/* Successful exit never returns. */
_Noreturn void toy_exit(int32_t code);
/* No args packet; EBX=0. */
int32_t toy_yield(void);
/* Sleep ticks. */
int32_t toy_sleep(uint32_t ticks);
/* Return wide ticks by output packet. */
int32_t toy_get_ticks(uint64_t *out);
/* User VA vector of bounded UapiText, max sixteen arguments. */
int32_t toy_spawn(const char *path, uint32_t length, const UapiText *argv, uint32_t argc, uint32_t flags, uint32_t *pid);
/* Target wait, block or try. */
int32_t toy_wait_pid(uint32_t pid, uint32_t mode, int32_t *code);
/* Returns count or negative UapiError. */
int32_t toy_ps(UapiProcessInfo *entries, uint32_t capacity);
/* Open or create with permitted flags. */
int32_t toy_open(const char *path, uint32_t length, uint32_t flags, uint32_t *fd);
/* Close validated descriptor. */
int32_t toy_close(uint32_t fd);
/* Count or negative UapiError. */
int32_t toy_read(uint32_t fd, void *data, uint32_t length);
/* Count or negative UapiError. */
int32_t toy_write(uint32_t fd, const void *data, uint32_t length);
/* Create file. */
int32_t toy_create(const char *path, uint32_t length);
/* Delete nonbusy/nonempty checked target. */
int32_t toy_delete(const char *path, uint32_t length);
/* Create directory. */
int32_t toy_mkdir(const char *path, uint32_t length);
/* Count or negative UapiError. */
int32_t toy_listdir(const char *path, uint32_t length, uint32_t start, UapiDirEntry *entries, uint32_t capacity);
/* No args packet. */
int32_t toy_console_clear(void);
/* Return object ID via output. */
int32_t toy_msg_create(uint32_t *id);
/* Blocking or try, <=256B. */
int32_t toy_msg_send(uint32_t id, const void *data, uint32_t length, uint32_t mode);
/* Count or negative error. */
int32_t toy_msg_receive(uint32_t id, void *data, uint32_t capacity, uint32_t mode);
/* Owner destroys queue. */
int32_t toy_msg_destroy(uint32_t id);
/* Return ID by output. */
int32_t toy_shm_create(uint32_t bytes, uint32_t *id);
/* Return user VA by output, never physical address. */
int32_t toy_shm_attach(uint32_t id, uint32_t *va);
/* Detach own valid mapping. */
int32_t toy_shm_detach(uint32_t id, uint32_t va);
/* Request destruction; current other attachments remain. */
int32_t toy_shm_destroy(uint32_t id);

#endif

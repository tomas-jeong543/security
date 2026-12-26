#ifndef TOYOS_USER_INCLUDE_TOYOS_RUNTIME_H
#define TOYOS_USER_INCLUDE_TOYOS_RUNTIME_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 interface candidate (not a runtime implementation). Freestanding runtime for independent flat programs; standard names but no hosted libc.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Per-process private arena; no kernel heap/lock. */
void user_heap_init(uint32_t start, uint32_t end);
/* 16B aligned private user allocation, NULL on error after implementation. */
void *malloc(size_t bytes);
/* Private heap only; validate bounds and metadata. */
void free(void *memory);
/* Bounded by valid caller NUL-terminated input. */
size_t strlen(const char *text);
/* Valid nonoverlapping user buffers only. */
void *memcpy(void *dst, const void *src, size_t bytes);
/* Minimal formatting; writes via toy_write, no kernel calls. */
int printf(const char *format, ...);

#endif

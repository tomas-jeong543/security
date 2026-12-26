#include "toyos_runtime.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

void user_heap_init(uint32_t start, uint32_t end)
{
    (void)start;
    (void)end;
    /* TODO(DIRECT): user_heap_init — Per-process private arena; no kernel heap/lock. */
    __builtin_trap();
}

void *malloc(size_t bytes)
{
    (void)bytes;
    /* TODO(DIRECT): malloc — 16B aligned private user allocation, NULL on error after implementation. */
    __builtin_trap();
}

void free(void *memory)
{
    (void)memory;
    /* TODO(DIRECT): free — Private heap only; validate bounds and metadata. */
    __builtin_trap();
}

size_t strlen(const char *text)
{
    (void)text;
    /* TODO(DIRECT): strlen — Bounded by valid caller NUL-terminated input. */
    __builtin_trap();
}

void *memcpy(void *dst, const void *src, size_t bytes)
{
    (void)dst;
    (void)src;
    (void)bytes;
    /* TODO(DIRECT): memcpy — Valid nonoverlapping user buffers only. */
    __builtin_trap();
}

int printf(const char *format, ...)
{
    (void)format;
    /* TODO(DIRECT): printf — Minimal formatting; writes via toy_write, no kernel calls. */
    __builtin_trap();
}


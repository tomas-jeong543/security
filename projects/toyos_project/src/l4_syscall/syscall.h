#ifndef TOYOS_SRC_L4_SYSCALL_SYSCALL_H
#define TOYOS_SRC_L4_SYSCALL_SYSCALL_H

#include <stdint.h>
#include <stddef.h>
#include "uapi.h"

/* v0.4 interface candidate (not a runtime implementation). L4 ABI/number dispatch; depends only on L3 public value/API headers. C/NASM frame and gate wiring reviewed before use.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Called only by Ring0 syscall assembly entry; snapshot and validate packet/nested input, dispatch L3, revalidate copy-out, map module errors. */
int32_t syscall_dispatch(uint32_t number, uint32_t args_va);

#endif

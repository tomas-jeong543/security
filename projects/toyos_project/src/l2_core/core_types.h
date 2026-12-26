#ifndef TOYOS_SRC_L2_CORE_CORE_TYPES_H
#define TOYOS_SRC_L2_CORE_CORE_TYPES_H

#include <stdint.h>
#include <stddef.h>

/* Value IDs are not pointers; validate authority and liveness through owner APIs.
 * No wire-format promise: syscall and disk formats are separate. */
typedef uint32_t ProcessId;
typedef uint32_t PhysAddr;
typedef uint32_t VirtAddr;
typedef uint32_t BlockId;
typedef uint32_t InodeId;
typedef uint32_t IpcId;
typedef uint32_t FileDescriptor;
typedef struct AddressSpace AddressSpace;
typedef struct Pcb Pcb;
typedef struct KernelLock KernelLock;
typedef struct WaitQueue WaitQueue;
typedef struct InterruptFrame InterruptFrame; /* shape deliberately deferred to C/NASM review */
typedef enum { PROCESS_NEW, PROCESS_READY, PROCESS_RUNNING, PROCESS_BLOCKED, PROCESS_TERMINATED } ProcessState;
typedef enum { CORE_READ, CORE_WRITE } CoreAccess;
#define CORE_USER_MAX 8u
#define CORE_USER_ARENA_BYTES (1024u * 1024u)
#define CORE_PAGE_BYTES 4096u
#define CORE_BLOCK_BYTES 4096u
#define CORE_FD_MAX 16u
#define CORE_NAME_MAX 31u
#define CORE_ARG_MAX 16u
#define CORE_SHELL_BYTES 256u

#endif

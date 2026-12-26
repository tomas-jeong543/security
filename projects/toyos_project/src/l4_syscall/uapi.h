#ifndef TOYOS_SRC_L4_SYSCALL_UAPI_H
#define TOYOS_SRC_L4_SYSCALL_UAPI_H

#include <stdint.h>
#include <stddef.h>

/* Candidate v1 numbers / wire layout: DD-C24 review before activation.
 * Fixed-width little-endian words, no native pointers. EBX=0 for no-argument calls.
 * All nonempty input packets begin with Version and byte size. EAX: >=0 success
 * (counts/IDs only where representable), negative UapiError otherwise.
 * Wide ticks and IDs/addresses use explicit output packets, so no signed-value ambiguity. */
enum { UAPI_VERSION=1, UAPI_INT_VECTOR=0x80 };
typedef uint32_t UapiVa;
typedef enum {
    SYS_GETPID=1, SYS_EXIT=2, SYS_YIELD=3, SYS_SLEEP=4, SYS_GET_TICKS=5,
    SYS_SPAWN=6, SYS_WAIT_PID=7, SYS_PS=8,
    SYS_OPEN=9, SYS_CLOSE=10, SYS_READ=11, SYS_WRITE=12, SYS_CREATE=13,
    SYS_DELETE=14, SYS_MKDIR=15, SYS_LISTDIR=16, SYS_CONSOLE_CLEAR=17,
    SYS_MSG_CREATE=18, SYS_MSG_SEND=19, SYS_MSG_RECEIVE=20, SYS_MSG_DESTROY=21,
    SYS_SHM_CREATE=22, SYS_SHM_ATTACH=23, SYS_SHM_DETACH=24, SYS_SHM_DESTROY=25
} UapiNumber;
typedef enum {
    UAPI_E_INVALID=-1, UAPI_E_FAULT=-2, UAPI_E_NOENT=-3, UAPI_E_NOSPC=-4,
    UAPI_E_AGAIN=-5, UAPI_E_PERM=-6, UAPI_E_BUSY=-7, UAPI_E_IO=-8,
    UAPI_E_NOT_FOREGROUND=-9, UAPI_E_DESTROYED=-10, UAPI_E_ROFS=-11,
    UAPI_E_BUFFER=-12, UAPI_E_EXISTS=-13, UAPI_E_NOTEMPTY=-14, UAPI_E_NOSYS=-127
} UapiError;
enum { UAPI_MODE_BLOCK=0, UAPI_MODE_TRY=1, UAPI_OPEN_READ=1, UAPI_OPEN_WRITE=2,
       UAPI_OPEN_CREATE=4, UAPI_OPEN_APPEND=8, UAPI_SPAWN_FOREGROUND=1 };
typedef struct { uint32_t version, size; } UapiHeader;
typedef struct { UapiHeader h; int32_t code; } UapiExit;
typedef struct { UapiHeader h; uint32_t ticks; } UapiSleep;
typedef struct { UapiHeader h; UapiVa out; } UapiOutput; /* getpid: u32; get_ticks: u64; msg_create: u32 */
typedef struct { UapiVa text; uint32_t length; } UapiText;
typedef struct { UapiHeader h; UapiText path; UapiVa argv; uint32_t argc, flags; UapiVa pid_out; } UapiSpawn;
typedef struct { UapiHeader h; uint32_t pid, mode; UapiVa code_out; } UapiWait;
typedef struct { UapiHeader h; UapiVa buffer; uint32_t capacity; } UapiPs;
typedef struct { uint32_t pid, parent, state, base_priority, effective_priority, reserved;
                 uint64_t cpu_ticks, ready_ticks, switches; } UapiProcessInfo;
typedef struct { UapiHeader h; UapiText path; uint32_t flags; UapiVa fd_out; } UapiOpen;
typedef struct { UapiHeader h; uint32_t fd; } UapiClose;
typedef struct { UapiHeader h; uint32_t fd; UapiVa buffer; uint32_t length; } UapiIo;
typedef struct { UapiHeader h; UapiText path; } UapiPath;
typedef struct { UapiHeader h; UapiText path; uint32_t start; UapiVa entries; uint32_t capacity; } UapiListdir;
typedef struct { uint32_t size, kind; char name[32]; } UapiDirEntry;
typedef struct { UapiHeader h; uint32_t id; } UapiObject;
typedef struct { UapiHeader h; uint32_t id; UapiVa buffer; uint32_t length, mode; } UapiMessage;
typedef struct { UapiHeader h; uint32_t bytes; UapiVa id_out; } UapiShmCreate;
typedef struct { UapiHeader h; uint32_t id; UapiVa va_out; } UapiShmAttach;
typedef struct { UapiHeader h; uint32_t id; UapiVa va; } UapiShmDetach;
_Static_assert(sizeof(UapiHeader)==8 && sizeof(UapiText)==8, "uapi header");
_Static_assert(sizeof(UapiOutput)==12 && sizeof(UapiExit)==12 && sizeof(UapiSleep)==12, "scalar packets");
_Static_assert(sizeof(UapiSpawn)==32 && offsetof(UapiSpawn,pid_out)==28 && sizeof(UapiWait)==20, "process packets");
_Static_assert(sizeof(UapiPs)==16 && sizeof(UapiProcessInfo)==48 && offsetof(UapiProcessInfo,cpu_ticks)==24, "ps packets");
_Static_assert(sizeof(UapiOpen)==24 && sizeof(UapiClose)==12 && sizeof(UapiIo)==20 && sizeof(UapiPath)==16, "file packets");
_Static_assert(sizeof(UapiListdir)==28 && sizeof(UapiDirEntry)==40, "directory packets");
_Static_assert(sizeof(UapiObject)==12 && sizeof(UapiMessage)==24 && sizeof(UapiShmCreate)==16 &&
               sizeof(UapiShmAttach)==16 && sizeof(UapiShmDetach)==16, "IPC packets");

#endif

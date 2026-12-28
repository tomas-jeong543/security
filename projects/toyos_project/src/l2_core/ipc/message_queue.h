#ifndef TOYOS_SRC_L2_CORE_IPC_MESSAGE_QUEUE_H
#define TOYOS_SRC_L2_CORE_IPC_MESSAGE_QUEUE_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). 16 queues, 16 messages each, 256B max; copies payload; FIFO and atomic block/wakeup.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    MSG_OK = 0,
    MSG_INVALID_ARG = -1,
    MSG_NOT_READY = -2,
    MSG_EXHAUSTED = -3,
    MSG_NOT_FOUND = -4,
    MSG_AGAIN = -5,
    MSG_DESTROYED = -6,
    MSG_PERMISSION = -7,
    MSG_BUFFER_TOO_SMALL = -8,
    MSG_BUSY = -9,
    MSG_NOT_IMPLEMENTED = -127
} MsgResult;

/* Process; reserve/init/publish queue, return ID only after complete. */
MsgResult msg_create(ProcessId owner, IpcId *out);
/* Blocking process; input kernel snapshot valid through call, no raw user pointer. */
MsgResult msg_send(ProcessId sender, IpcId queue, const void *kernel_data, ByteCount length);
/* Process; no sleep, AGAIN if full. */
MsgResult msg_try_send(ProcessId sender, IpcId queue, const void *kernel_data, ByteCount length);
/* Blocking process; bounded kernel buffer, insufficient capacity does not dequeue. */
MsgResult msg_receive(ProcessId receiver, IpcId queue, void *kernel_data, ByteCount capacity, ByteCount *length);
/* Process; no sleep, AGAIN if empty. */
MsgResult msg_try_receive(ProcessId receiver, IpcId queue, void *kernel_data, ByteCount capacity, ByteCount *length);
/* Owner only; mark pending, wake waiters with destroyed status, retire after refs gone. */
MsgResult msg_destroy(ProcessId requester, IpcId queue);
/* Reaper; terminate calls/owned queues and release refs without harming unrelated live owners. */
MsgResult msg_cleanup_process(ProcessId pid);

#endif

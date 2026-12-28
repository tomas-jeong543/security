#include "message_queue.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

MsgResult msg_create(ProcessId owner, IpcId *out)
{
    (void)owner;
    (void)out;
    /* TODO(MSG): msg_create — Process; reserve/init/publish queue, return ID only after complete. */
    return MSG_NOT_IMPLEMENTED;
}

MsgResult msg_send(ProcessId sender, IpcId queue, const void *kernel_data, ByteCount length)
{
    (void)sender;
    (void)queue;
    (void)kernel_data;
    (void)length;
    /* TODO(MSG): msg_send — Blocking process; input kernel snapshot valid through call, no raw user pointer. */
    return MSG_NOT_IMPLEMENTED;
}

MsgResult msg_try_send(ProcessId sender, IpcId queue, const void *kernel_data, ByteCount length)
{
    (void)sender;
    (void)queue;
    (void)kernel_data;
    (void)length;
    /* TODO(MSG): msg_try_send — Process; no sleep, AGAIN if full. */
    return MSG_NOT_IMPLEMENTED;
}

MsgResult msg_receive(ProcessId receiver, IpcId queue, void *kernel_data, ByteCount capacity, ByteCount *length)
{
    (void)receiver;
    (void)queue;
    (void)kernel_data;
    (void)capacity;
    (void)length;
    /* TODO(MSG): msg_receive — Blocking process; bounded kernel buffer, insufficient capacity does not dequeue. */
    return MSG_NOT_IMPLEMENTED;
}

MsgResult msg_try_receive(ProcessId receiver, IpcId queue, void *kernel_data, ByteCount capacity, ByteCount *length)
{
    (void)receiver;
    (void)queue;
    (void)kernel_data;
    (void)capacity;
    (void)length;
    /* TODO(MSG): msg_try_receive — Process; no sleep, AGAIN if empty. */
    return MSG_NOT_IMPLEMENTED;
}

MsgResult msg_destroy(ProcessId requester, IpcId queue)
{
    (void)requester;
    (void)queue;
    /* TODO(MSG): msg_destroy — Owner only; mark pending, wake waiters with destroyed status, retire after refs gone. */
    return MSG_NOT_IMPLEMENTED;
}

MsgResult msg_cleanup_process(ProcessId pid)
{
    (void)pid;
    /* TODO(MSG): msg_cleanup_process — Reaper; terminate calls/owned queues and release refs without harming unrelated live owners. */
    return MSG_NOT_IMPLEMENTED;
}


#include "block.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

BlockResult block_init(uint8_t fs_channel, uint8_t fs_drive, uint8_t boot_channel, uint8_t boot_drive)
{
    (void)fs_channel;
    (void)fs_drive;
    (void)boot_channel;
    (void)boot_drive;
    /* TODO(BLOCK): block_init — Boot: identify distinct 64MiB FS device, reject same/unknown/undersized drive; no format. */
    return BLOCK_NOT_IMPLEMENTED;
}

BlockResult block_alloc(BlockId *out)
{
    (void)out;
    /* TODO(BLOCK): block_alloc — Process; First Fit under metadata lock, reserve before publication. */
    return BLOCK_NOT_IMPLEMENTED;
}

BlockResult block_free(BlockId block)
{
    (void)block;
    /* TODO(BLOCK): block_free — Process; only unreferenced allocated block after durable parent unlink. */
    return BLOCK_NOT_IMPLEMENTED;
}

BlockResult block_read(BlockId block, void *buffer, ByteCount capacity)
{
    (void)block;
    (void)buffer;
    (void)capacity;
    /* TODO(BLOCK): block_read — Process; exactly 4096B to kernel buffer; synchronize cache/ATA. */
    return BLOCK_NOT_IMPLEMENTED;
}

BlockResult block_write(BlockId block, const void *buffer, ByteCount length)
{
    (void)block;
    (void)buffer;
    (void)length;
    /* TODO(BLOCK): block_write — Process; exactly 4096B write-through; invalidate cache on I/O failure. */
    return BLOCK_NOT_IMPLEMENTED;
}

BlockResult block_flush(void)
{
    /* TODO(BLOCK): block_flush — Process; serialize ATA flush, return persistence errors. */
    return BLOCK_NOT_IMPLEMENTED;
}

BlockResult block_rebuild_bitmap(const uint8_t *verified_bitmap, ByteCount length)
{
    (void)verified_bitmap;
    (void)length;
    /* TODO(BLOCK): block_rebuild_bitmap — Mount recovery only; after complete unambiguous ownership scan, no speculative frees. */
    return BLOCK_NOT_IMPLEMENTED;
}


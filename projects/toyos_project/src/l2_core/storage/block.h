#ifndef TOYOS_SRC_L2_CORE_STORAGE_BLOCK_H
#define TOYOS_SRC_L2_CORE_STORAGE_BLOCK_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). 4KiB blocks, bitmap/cache and serialized ATA transactions; never write boot image.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    BLOCK_OK = 0,
    BLOCK_INVALID_ARG = -1,
    BLOCK_NOT_READY = -2,
    BLOCK_EXHAUSTED = -3,
    BLOCK_OUT_OF_RANGE = -4,
    BLOCK_IO_ERROR = -5,
    BLOCK_CORRUPT = -6,
    BLOCK_BUSY = -7,
    BLOCK_READ_ONLY = -8,
    BLOCK_NOT_IMPLEMENTED = -127
} BlockResult;

/* Boot: identify distinct 64MiB FS device, reject same/unknown/undersized drive; no format. */
BlockResult block_init(uint8_t fs_channel, uint8_t fs_drive, uint8_t boot_channel, uint8_t boot_drive);
/* Process; First Fit under metadata lock, reserve before publication. */
BlockResult block_alloc(BlockId *out);
/* Process; only unreferenced allocated block after durable parent unlink. */
BlockResult block_free(BlockId block);
/* Process; exactly 4096B to kernel buffer; synchronize cache/ATA. */
BlockResult block_read(BlockId block, void *buffer, ByteCount capacity);
/* Process; exactly 4096B write-through; invalidate cache on I/O failure. */
BlockResult block_write(BlockId block, const void *buffer, ByteCount length);
/* Process; serialize ATA flush, return persistence errors. */
BlockResult block_flush(void);
/* Mount recovery only; after complete unambiguous ownership scan, no speculative frees. */
BlockResult block_rebuild_bitmap(const uint8_t *verified_bitmap, ByteCount length);

#endif

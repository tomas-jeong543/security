#ifndef TOYOS_SRC_L2_CORE_STORAGE_BTREE_H
#define TOYOS_SRC_L2_CORE_STORAGE_BTREE_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Logical-to-physical B+ Tree; node size 4KiB; no redistribution/merge.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    BTREE_OK = 0,
    BTREE_INVALID_ARG = -1,
    BTREE_NOT_FOUND = -2,
    BTREE_ALREADY_MAPPED = -3,
    BTREE_EXHAUSTED = -4,
    BTREE_CORRUPT = -5,
    BTREE_IO_ERROR = -6,
    BTREE_PARTIAL = -7,
    BTREE_NOT_IMPLEMENTED = -127
} BtreeResult;

/* Borrow stable tree root under FsCore-owned inode serialization; no allocation. */
BtreeResult tree_search(BlockId root, uint32_t logical, BlockId *physical);
/* Insert unique mapping, split as needed; commit root on success; existing valid root preserved on recoverable failure. */
BtreeResult tree_insert(BlockId *root, uint32_t logical, BlockId physical);
/* Remove logical key, update separators/links, collapse empty/root; caller frees data after durable unlink. */
BtreeResult tree_delete(BlockId *root, uint32_t logical, BlockId *removed);
/* Verify bounds, sorted keys, separator/leaf depth, cycles and leaf links; mount scan. */
BtreeResult tree_validate(BlockId root);
/* Delete tree/data references and reclaim with durable ordering; on I/O failure report partial/uncertain state. */
BtreeResult tree_remove_all(BlockId *root);

#endif

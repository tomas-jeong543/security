#include "btree.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

BtreeResult tree_search(BlockId root, uint32_t logical, BlockId *physical)
{
    (void)root;
    (void)logical;
    (void)physical;
    /* TODO(BTREE): tree_search — Borrow stable tree root under FsCore-owned inode serialization; no allocation. */
    return BTREE_NOT_IMPLEMENTED;
}

BtreeResult tree_insert(BlockId *root, uint32_t logical, BlockId physical)
{
    (void)root;
    (void)logical;
    (void)physical;
    /* TODO(BTREE): tree_insert — Insert unique mapping, split as needed; commit root on success; existing valid root preserved on recoverable failure. */
    return BTREE_NOT_IMPLEMENTED;
}

BtreeResult tree_delete(BlockId *root, uint32_t logical, BlockId *removed)
{
    (void)root;
    (void)logical;
    (void)removed;
    /* TODO(BTREE): tree_delete — Remove logical key, update separators/links, collapse empty/root; caller frees data after durable unlink. */
    return BTREE_NOT_IMPLEMENTED;
}

BtreeResult tree_validate(BlockId root)
{
    (void)root;
    /* TODO(BTREE): tree_validate — Verify bounds, sorted keys, separator/leaf depth, cycles and leaf links; mount scan. */
    return BTREE_NOT_IMPLEMENTED;
}

BtreeResult tree_remove_all(BlockId *root)
{
    (void)root;
    /* TODO(BTREE): tree_remove_all — Delete tree/data references and reclaim with durable ordering; on I/O failure report partial/uncertain state. */
    return BTREE_NOT_IMPLEMENTED;
}


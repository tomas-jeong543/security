#include "ata.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

AtaResult ata_probe(AtaDevice device, AtaInfo *out)
{
    (void)device;
    (void)out;
    /* TODO(ATA): ata_probe — Boot/process; identify concrete bus/device/capacity, no implicit format. */
    return ATA_NOT_IMPLEMENTED;
}

AtaResult ata_read(AtaDevice device, uint32_t lba, uint16_t sectors, void *buffer, uint32_t buffer_bytes, uint16_t *done)
{
    (void)device;
    (void)lba;
    (void)sectors;
    (void)buffer;
    (void)buffer_bytes;
    (void)done;
    /* TODO(ATA): ata_read — Caller holds L2 transfer serialization; bounded polling; done is partial-transfer exception. */
    return ATA_NOT_IMPLEMENTED;
}

AtaResult ata_write(AtaDevice device, uint32_t lba, uint16_t sectors, const void *buffer, uint32_t buffer_bytes, uint16_t *done)
{
    (void)device;
    (void)lba;
    (void)sectors;
    (void)buffer;
    (void)buffer_bytes;
    (void)done;
    /* TODO(ATA): ata_write — Same as read; failure may have changed disk; never claim rollback. */
    return ATA_NOT_IMPLEMENTED;
}

AtaResult ata_flush(AtaDevice device)
{
    (void)device;
    /* TODO(ATA): ata_flush — Caller serializes; bounded timeout; report durable-transfer failure. */
    return ATA_NOT_IMPLEMENTED;
}


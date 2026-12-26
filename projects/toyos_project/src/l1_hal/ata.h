#ifndef TOYOS_SRC_L1_HAL_ATA_H
#define TOYOS_SRC_L1_HAL_ATA_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 interface candidate (not a runtime implementation). ATA PIO command mechanism; L2 owns serialization and FS-device binding.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    ATA_OK = 0,
    ATA_INVALID_ARG = -1,
    ATA_OUT_OF_RANGE = -2,
    ATA_UNAVAILABLE = -3,
    ATA_TIMEOUT = -4,
    ATA_DEVICE_ERROR = -5,
    ATA_PARTIAL = -6,
    ATA_IO_ERROR = -7,
    ATA_NOT_IMPLEMENTED = -127
} AtaResult;

typedef struct { uint8_t channel, drive; } AtaDevice;
typedef struct { uint32_t sector_count; uint16_t sector_bytes; } AtaInfo;
/* Boot/process; identify concrete bus/device/capacity, no implicit format. */
AtaResult ata_probe(AtaDevice device, AtaInfo *out);
/* Caller holds L2 transfer serialization; bounded polling; done is partial-transfer exception. */
AtaResult ata_read(AtaDevice device, uint32_t lba, uint16_t sectors, void *buffer, uint32_t buffer_bytes, uint16_t *done);
/* Same as read; failure may have changed disk; never claim rollback. */
AtaResult ata_write(AtaDevice device, uint32_t lba, uint16_t sectors, const void *buffer, uint32_t buffer_bytes, uint16_t *done);
/* Caller serializes; bounded timeout; report durable-transfer failure. */
AtaResult ata_flush(AtaDevice device);

#endif

#ifndef TOYOS_COMMON_VALUES_H
#define TOYOS_COMMON_VALUES_H
#include <stdint.h>

/* DT-01..04: internal C values only. No manager dependency or wire ABI. */
#define TOY_VALUE(name, repr) \
    typedef struct { repr value; } name; \
    _Static_assert(sizeof(name) == sizeof(repr), #name " size")

TOY_VALUE(ProcessId, uint32_t);
TOY_VALUE(FileDescriptor, uint32_t);
TOY_VALUE(PhysAddr, uint32_t);
TOY_VALUE(VirtAddr, uint32_t);
TOY_VALUE(BlockId, uint32_t);
TOY_VALUE(SectorId, uint32_t);
TOY_VALUE(InodeId, uint32_t);
TOY_VALUE(IpcId, uint32_t);

TOY_VALUE(ByteCount, uint32_t);
TOY_VALUE(ByteOffset, uint32_t);
TOY_VALUE(SeekDelta, int32_t);
TOY_VALUE(BlockCount, uint32_t);
TOY_VALUE(PageCount, uint32_t);
TOY_VALUE(SectorCount, uint32_t);
TOY_VALUE(EntryCount, uint32_t);
TOY_VALUE(TickCount, uint64_t);
TOY_VALUE(TickDuration, uint32_t);
TOY_VALUE(FrequencyHz, uint32_t);
#undef TOY_VALUE

/* Reserved internal sentinels. Never serialize without boundary validation.
 * No invalid address sentinel: 0 and UINT32_MAX are representable addresses.
 * Allocators must skip reserved codes, including at PID/generation wrap. */
#define PROCESS_ID_INVALID ((ProcessId){UINT32_MAX})
#define FILE_DESCRIPTOR_INVALID ((FileDescriptor){UINT32_MAX})
#define BLOCK_ID_INVALID ((BlockId){UINT32_MAX})
#define SECTOR_ID_INVALID ((SectorId){UINT32_MAX})
#define INODE_ID_INVALID ((InodeId){UINT32_MAX})
#define IPC_ID_INVALID ((IpcId){UINT32_MAX})
#endif

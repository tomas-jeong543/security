#ifndef TOYOS_COMMON_UNITS_H
#define TOYOS_COMMON_UNITS_H
#include "values.h"
#include <stdbool.h>
typedef enum {
    UNIT_OK = 0, UNIT_INVALID_ARG = -1, UNIT_OVERFLOW = -2,
    UNIT_NOT_IMPLEMENTED = -127
} UnitResult;

/* All contexts, no blocking. Only write the borrowed output on success. */
UnitResult blocks_to_sectors(BlockCount blocks, SectorCount *out);
UnitResult bytes_to_pages(ByteCount bytes, PageCount *out);
bool is_page_aligned(PhysAddr address);
bool address_range_valid(PhysAddr address, ByteCount length);
#endif

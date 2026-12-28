#include "units.h"
#include <stddef.h>

#define SECTORS_PER_BLOCK 8u
#define PAGE_SIZE_BYTES 4096u

UnitResult blocks_to_sectors(BlockCount blocks, SectorCount *out)
{
    if (out == NULL) {
        return UNIT_INVALID_ARG;
    }
    if (blocks.value > UINT32_MAX / SECTORS_PER_BLOCK) {
        return UNIT_OVERFLOW;
    }
    out->value = blocks.value * SECTORS_PER_BLOCK;
    return UNIT_OK;
}

UnitResult bytes_to_pages(ByteCount bytes, PageCount *out)
{
    uint32_t page_count, quotient, remainder;
    if (out == NULL) {
        return UNIT_INVALID_ARG;
    }
    quotient = bytes.value / PAGE_SIZE_BYTES;
    remainder = bytes.value % PAGE_SIZE_BYTES;
    page_count = quotient;
    if (remainder > 0) {
        page_count++;
    }
    out->value = page_count;
    return UNIT_OK;
}

bool is_page_aligned(PhysAddr address)
{
    return address.value % PAGE_SIZE_BYTES == 0;
}

bool address_range_valid(PhysAddr address, ByteCount length)
{
    uint32_t left_len;
    if (length.value == 0) {
        return false;
    }
    left_len = UINT32_MAX - address.value;
    if (left_len < length.value - 1) {
        return false;
    }
    return true;
}

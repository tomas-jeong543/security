#include "common/units.h"
#include <stdio.h>
static int failures;
#define CHECK(test) do { if (!(test)) { printf("FAIL line %d: %s\n", __LINE__, #test); ++failures; } } while (0)

int main(void)
{
    SectorCount sectors = {77};
    PageCount pages = {77};
    CHECK(blocks_to_sectors((BlockCount){1}, NULL) == UNIT_INVALID_ARG);
    CHECK(blocks_to_sectors((BlockCount){0}, &sectors) == UNIT_OK && sectors.value == 0);
    CHECK(blocks_to_sectors((BlockCount){10}, &sectors) == UNIT_OK && sectors.value == 80);
    CHECK(blocks_to_sectors((BlockCount){536870911}, &sectors) == UNIT_OK && sectors.value == 4294967288u);
    sectors.value = 77;
    CHECK(blocks_to_sectors((BlockCount){536870912}, &sectors) == UNIT_OVERFLOW && sectors.value == 77);
    CHECK(bytes_to_pages((ByteCount){1}, NULL) == UNIT_INVALID_ARG);
    CHECK(bytes_to_pages((ByteCount){0}, &pages) == UNIT_OK && pages.value == 0);
    CHECK(bytes_to_pages((ByteCount){1}, &pages) == UNIT_OK && pages.value == 1);
    CHECK(bytes_to_pages((ByteCount){4096}, &pages) == UNIT_OK && pages.value == 1);
    CHECK(bytes_to_pages((ByteCount){4097}, &pages) == UNIT_OK && pages.value == 2);
    CHECK(bytes_to_pages((ByteCount){UINT32_MAX}, &pages) == UNIT_OK && pages.value == 1048576);
    CHECK(is_page_aligned((PhysAddr){0}));
    CHECK(is_page_aligned((PhysAddr){0xfffff000}));
    CHECK(!is_page_aligned((PhysAddr){4095}));
    CHECK(!is_page_aligned((PhysAddr){4097}));
    CHECK(!address_range_valid((PhysAddr){0}, (ByteCount){0}));
    CHECK(address_range_valid((PhysAddr){0}, (ByteCount){4096}));
    CHECK(address_range_valid((PhysAddr){0}, (ByteCount){UINT32_MAX}));
    CHECK(address_range_valid((PhysAddr){UINT32_MAX}, (ByteCount){1}));
    CHECK(!address_range_valid((PhysAddr){UINT32_MAX}, (ByteCount){2}));
    CHECK(address_range_valid((PhysAddr){0xfffff000}, (ByteCount){4096}));
    CHECK(!address_range_valid((PhysAddr){0xfffff000}, (ByteCount){4097}));
    printf("TODO-01: %d failed / 22 checks\n", failures);
    return failures != 0;
}

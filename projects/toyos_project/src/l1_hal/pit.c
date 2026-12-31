#include "pit.h"
#include "port_io.h"

#define PIT_INPUT_HZ       1193182u
#define PIT_MIN_DIVISOR    2u
#define PIT_MAX_DIVISOR    65536u

#define PIT_CONTROL_PORT   0x43u
#define PIT_CHANNEL0_PORT  0x40u
#define PIT_MODE2_CONTROL  0x34u

static PitResult pit_prepare_count(FrequencyHz hz,
                                  uint8_t *low,
                                  uint8_t *high)
{
    if (hz.value == 0) {
        return PIT_INVALID_ARG;
    }

    uint32_t divisor = PIT_INPUT_HZ / hz.value;
    if (divisor < PIT_MIN_DIVISOR || divisor > PIT_MAX_DIVISOR) {
        return PIT_INVALID_ARG;
    }

    /* The 16-bit encoding of 65536 is zero. */
    uint16_t divisor16 = (uint16_t)divisor;
    *low = divisor16 & 0xff;
    *high = (divisor16 & 0xff00) >> 8;

    return PIT_OK;
}

PitResult pit_configure(FrequencyHz hz)
{
    uint8_t low = 0;
    uint8_t high = 0;

    PitResult result = pit_prepare_count(hz, &low, &high);
    if (result != PIT_OK)
        return result;

    outb(PIT_CONTROL_PORT, PIT_MODE2_CONTROL);
    outb(PIT_CHANNEL0_PORT, low);
    outb(PIT_CHANNEL0_PORT, high);

    return PIT_OK;
}

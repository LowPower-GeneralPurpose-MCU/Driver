#include "soc.h"
#include "soc_mmio.h"

static uint64_t soc_mtime(void)
{
    uint32_t hi;
    uint32_t lo;
    do {
        hi = SOC_MTIME_HI;
        lo = SOC_MTIME_LO;
    } while (hi != SOC_MTIME_HI);
    return ((uint64_t)hi << 32) | lo;
}

void soc_delay_ms(uint32_t ms)
{
    uint64_t ticks = ((uint64_t)ms * (uint64_t)SOC_RTC_HZ) / 1000ull;
    uint64_t start;
    if (ms != 0u && ticks == 0ull) {
        ticks = 1ull;
    }
    start = soc_mtime();
    while ((soc_mtime() - start) < ticks) {
    }
}

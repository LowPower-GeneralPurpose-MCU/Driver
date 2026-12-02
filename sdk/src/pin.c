#include "soc.h"
#include "soc_mmio.h"
#include "pin_table.h"

soc_status_t soc_pin_config(uint32_t pin, uint32_t function)
{
    uint32_t af = 0u;
    if (!soc_pin_lookup(pin, function, &af)) {
        return SOC_ERR_ARG;
    }
    soc_pinmux_set(pin, af);
    return SOC_OK;
}

uint32_t soc_clock_hz(void)
{
    return SOC_CLK_HZ;
}

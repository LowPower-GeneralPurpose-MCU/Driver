#include "pin_table.h"

/* AF1, AF2, AF3 for pad mod 16. 255 is the RTL reserved code.
 * The rows match apb_pinmux.v af_func and sdk/pinmux.json. */
static const uint8_t soc_pin_af[16][3] = {
    {1, 12, 255},
    {2, 13, 255},
    {3, 14, 255},
    {4, 15, 255},
    {5, 16, 255},
    {6, 17, 255},
    {7, 18, 255},
    {8, 19, 255},
    {9, 11, 3},
    {10, 255, 4},
    {255, 12, 1},
    {255, 13, 2},
    {255, 16, 9},
    {255, 17, 10},
    {255, 11, 8},
    {255, 255, 255}
};

int soc_pin_lookup(uint32_t pin, uint32_t function, uint32_t *af)
{
    uint32_t slot;
    if (pin > 31u || af == 0) {
        return 0;
    }
    if (function == SOC_PIN_GPIO) {
        *af = 0u;
        return 1;
    }
    for (slot = 0u; slot < 3u; slot++) {
        if (soc_pin_af[pin & 15u][slot] == function) {
            *af = slot + 1u;
            return 1;
        }
    }
    return 0;
}

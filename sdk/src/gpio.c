#include "soc.h"
#include "soc_mmio.h"

static int pin_allowed(uint32_t pin)
{
    if (pin > 31u) {
        return 0;
    }
    /* PA0 and PA1 are the UART console after reset. */
    if (pin < 2u) {
        return 0;
    }
    return 1;
}

soc_status_t soc_gpio_config(uint32_t pin, uint32_t mode)
{
    uint32_t mask;
    if (!pin_allowed(pin)) {
        return SOC_ERR_ARG;
    }
    if (mode != SOC_GPIO_INPUT && mode != SOC_GPIO_OUTPUT) {
        return SOC_ERR_ARG;
    }
    SOC_SYSCON_GATE = SOC_SYSCON_GATE | SOC_CLK_GPIO;
    soc_pinmux_set(pin, 0u);
    mask = 1u << pin;
    if (mode == SOC_GPIO_OUTPUT) {
        SOC_GPIO_DIR = SOC_GPIO_DIR | mask;
    } else {
        SOC_GPIO_DIR = SOC_GPIO_DIR & ~mask;
    }
    return SOC_OK;
}

soc_status_t soc_gpio_write(uint32_t pin, uint32_t level)
{
    uint32_t mask;
    if (!pin_allowed(pin)) {
        return SOC_ERR_ARG;
    }
    mask = 1u << pin;
    if (level) {
        SOC_GPIO_OUT = SOC_GPIO_OUT | mask;
    } else {
        SOC_GPIO_OUT = SOC_GPIO_OUT & ~mask;
    }
    return SOC_OK;
}

soc_status_t soc_gpio_toggle(uint32_t pin)
{
    uint32_t mask;
    if (!pin_allowed(pin)) {
        return SOC_ERR_ARG;
    }
    mask = 1u << pin;
    SOC_GPIO_OUT = SOC_GPIO_OUT ^ mask;
    return SOC_OK;
}

soc_status_t soc_gpio_read(uint32_t pin, uint32_t *level)
{
    if (!pin_allowed(pin) || level == 0) {
        return SOC_ERR_ARG;
    }
    *level = (SOC_GPIO_IN >> pin) & 1u;
    return SOC_OK;
}

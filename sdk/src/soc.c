#include "soc.h"
#include "soc_mmio.h"

extern void soc_uart_hw_init(void);

static void soc_put_hex(uint32_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    int shift;
    char text[11];
    text[0] = '0';
    text[1] = 'x';
    for (shift = 0; shift < 8; shift++) {
        text[2 + shift] = digits[(value >> (28 - 4 * shift)) & 0xFu];
    }
    text[10] = '\0';
    soc_uart_write(text);
}

soc_status_t soc_init(void)
{
    SOC_SYSCON_GATE = SOC_SYSCON_GATE | SOC_CLK_UART | SOC_CLK_GPIO;
    soc_uart_hw_init();
    return soc_gpio_config(SOC_LED_PIN, SOC_GPIO_OUTPUT);
}

void soc_trap_report(uint32_t mcause, uint32_t mepc, uint32_t mtval)
{
    soc_uart_hw_init();
    soc_uart_write("\r\nBOOT: trap mcause=");
    soc_put_hex(mcause);
    soc_uart_write(" mepc=");
    soc_put_hex(mepc);
    soc_uart_write(" mtval=");
    soc_put_hex(mtval);
    soc_uart_write("\r\n");
}

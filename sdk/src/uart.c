#include "soc.h"
#include "soc_mmio.h"

void soc_uart_hw_init(void)
{
    uint32_t tx_div = SOC_CLK_HZ / SOC_UART_BAUD;
    uint32_t rx_div = SOC_CLK_HZ / (16u * SOC_UART_BAUD);
    if (tx_div == 0u) {
        tx_div = 1u;
    }
    if (rx_div == 0u) {
        rx_div = 1u;
    }
    SOC_SYSCON_GATE = SOC_SYSCON_GATE | SOC_CLK_UART;
    SOC_UART_CLK_DIV = (rx_div << 16) | (tx_div & 0xFFFFu);
}

soc_status_t soc_uart_write_n(const uint8_t *data, uint32_t length)
{
    uint32_t i;
    if (data == 0) {
        return SOC_ERR_ARG;
    }
    for (i = 0; i < length; i++) {
        uint32_t start = soc_cycle();
        while (SOC_UART_STATUS & SOC_UART_TX_FULL) {
            if ((soc_cycle() - start) > (SOC_CLK_HZ / 10u)) {
                return SOC_ERR_TIMEOUT;
            }
        }
        SOC_UART_TX = data[i];
    }
    return SOC_OK;
}

soc_status_t soc_uart_write(const char *text)
{
    const char *p;
    if (text == 0) {
        return SOC_ERR_ARG;
    }
    for (p = text; *p != '\0'; p++) {
        soc_status_t status = soc_uart_write_n((const uint8_t *)p, 1u);
        if (status != SOC_OK) {
            return status;
        }
    }
    return SOC_OK;
}

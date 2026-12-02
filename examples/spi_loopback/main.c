#include "soc.h"

int main(void)
{
    uint8_t rx = 0;
    soc_init();
    soc_spi_init(1000000u);
    soc_spi_cs(1);
    if (soc_spi_transfer(0xA5u, &rx) != SOC_OK) {
        soc_uart_write("spi timeout\r\n");
        for (;;) {
        }
    }
    soc_spi_cs(0);
    soc_uart_write(rx == 0xA5u ? "spi loopback ok\r\n" : "spi loopback mismatch\r\n");
    for (;;) {
    }
}

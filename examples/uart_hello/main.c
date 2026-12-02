#include "soc.h"

int main(void)
{
    soc_init();
    soc_uart_write("Hello from RISC-V SoC!\r\n");
    for (;;) {
    }
}

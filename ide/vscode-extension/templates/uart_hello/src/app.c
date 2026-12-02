#include "app.h"
#include "soc.h"

void app_start(void)
{
    soc_uart_write("Hello from RISC-V SoC!\r\n");
}

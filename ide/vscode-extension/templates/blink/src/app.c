#include "app.h"
#include "soc.h"

void app_start(void)
{
    soc_uart_write("gpio blink\r\n");
}

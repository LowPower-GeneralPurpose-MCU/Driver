#include "app.h"
#include "soc.h"

void app_start(void)
{
    soc_uart_write("Hello from src/app.c\r\n");
}

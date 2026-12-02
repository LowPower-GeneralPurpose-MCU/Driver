#include "soc.h"

int main(void)
{
    soc_init();
    soc_uart_write("gpio blink\r\n");
    for (;;) {
        soc_gpio_toggle(SOC_LED_PIN);
        soc_delay_ms(500);
    }
}

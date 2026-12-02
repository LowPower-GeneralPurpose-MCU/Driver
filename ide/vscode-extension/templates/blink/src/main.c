#include "app.h"
#include "soc.h"

int main(void)
{
    soc_init();
    app_start();
    for (;;) {
        soc_gpio_toggle(SOC_LED_PIN);
        soc_delay_ms(500);
    }
}

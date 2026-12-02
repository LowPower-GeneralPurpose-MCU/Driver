#include "app.h"
#include "soc.h"

namespace {
bool constructed = false;

struct Banner {
    Banner() { constructed = true; }
};

Banner banner;
}

extern "C" void app_start(void)
{
    if (constructed) {
        soc_uart_write("Hello from C++\r\n");
    }
}

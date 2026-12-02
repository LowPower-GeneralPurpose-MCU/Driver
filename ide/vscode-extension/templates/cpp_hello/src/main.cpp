#include "app.h"
#include "soc.h"

extern "C" int main(void)
{
    soc_init();
    app_start();
    for (;;) {
    }
}

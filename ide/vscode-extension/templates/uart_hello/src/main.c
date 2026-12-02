#include "app.h"
#include "soc.h"

int main(void)
{
    soc_init();
    app_start();
    for (;;) {
    }
}

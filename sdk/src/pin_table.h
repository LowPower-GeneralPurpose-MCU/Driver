#ifndef PIN_TABLE_H
#define PIN_TABLE_H

#include <stdint.h>
#include "soc.h"

/* Returns 1 and writes the AFSEL value 0..3. Returns 0 when the pad
 * cannot perform that function. */
int soc_pin_lookup(uint32_t pin, uint32_t function, uint32_t *af);

#endif

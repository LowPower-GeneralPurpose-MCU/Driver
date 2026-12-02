#ifndef SD_SPI_H
#define SD_SPI_H

#include <stdint.h>
#include "soc_status.h"

typedef struct {
    int sdhc; /* 1 when CMD58 says the card uses block addresses */
} sd_card_t;

soc_status_t sd_init(sd_card_t *card);
soc_status_t sd_read_block(const sd_card_t *card, uint32_t lba, uint8_t data[512]);

#endif

#ifndef SD_CMD_H
#define SD_CMD_H

#include <stdint.h>

#define SD_CMD0   0u
#define SD_CMD8   8u
#define SD_CMD16  16u
#define SD_CMD17  17u
#define SD_CMD41  41u
#define SD_CMD55  55u
#define SD_CMD58  58u

#define SD_R1_IDLE      0x01u
#define SD_R1_ILLEGAL   0x04u
#define SD_TOKEN_DATA   0xFEu
#define SD_BLOCK        512u

/* CRC-7 with the end bit set, as required on an SPI-mode command frame. */
uint8_t sd_crc7(const uint8_t *data, uint32_t length);

/* Build a 6-byte command. arg is big-endian on the wire. */
void sd_build_cmd(uint8_t index, uint32_t arg, uint8_t frame[6]);

#endif

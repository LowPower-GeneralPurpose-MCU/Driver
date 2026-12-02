#include "sd_cmd.h"

uint8_t sd_crc7(const uint8_t *data, uint32_t length)
{
    uint8_t crc = 0;
    uint32_t i;
    for (i = 0; i < length; i++) {
        uint8_t byte = data[i];
        int bit;
        for (bit = 0; bit < 8; bit++) {
            crc <<= 1;
            if ((byte ^ crc) & 0x80u) {
                crc ^= 0x09u;
            }
            byte <<= 1;
        }
    }
    return (uint8_t)((crc << 1) | 0x01u);
}

void sd_build_cmd(uint8_t index, uint32_t arg, uint8_t frame[6])
{
    frame[0] = (uint8_t)(0x40u | (index & 0x3Fu));
    frame[1] = (uint8_t)(arg >> 24);
    frame[2] = (uint8_t)(arg >> 16);
    frame[3] = (uint8_t)(arg >> 8);
    frame[4] = (uint8_t)arg;
    frame[5] = sd_crc7(frame, 5u);
}

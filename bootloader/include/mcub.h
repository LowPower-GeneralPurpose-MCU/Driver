#ifndef MCUB_H
#define MCUB_H

#include <stdint.h>

#define MCUB_MAGIC     0x4255434Du
#define MCUB_VERSION   2u
#define MCUB_HEADER    64u
#define MCUB_FLAG_CRC  1u

typedef enum {
    MCUB_OK = 0,
    MCUB_ERR_MAGIC,
    MCUB_ERR_VERSION,
    MCUB_ERR_SOC,
    MCUB_ERR_FLAGS,
    MCUB_ERR_SIZE,
    MCUB_ERR_RANGE,
    MCUB_ERR_ENTRY,
    MCUB_ERR_CRC,
    MCUB_ERR_TRUNCATED
} mcub_status_t;

typedef struct {
    uint32_t entry;
    uint32_t load;
    uint32_t length;
    uint32_t crc32;
} mcub_view_t;

uint32_t mcub_crc32(const uint8_t *data, uint32_t length);

/* image_len is the number of bytes available, including the 64-byte header.
 * app_limit is the maximum payload size. The payload must lie entirely in
 * [app_base, app_base + app_limit). */
mcub_status_t mcub_check(const uint8_t *image, uint32_t image_len,
                         uint32_t expect_soc, uint32_t app_base,
                         uint32_t app_limit, mcub_view_t *out);

const char *mcub_status_text(mcub_status_t status);

#endif

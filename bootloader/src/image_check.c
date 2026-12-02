#include "mcub.h"

uint32_t mcub_crc32(const uint8_t *data, uint32_t length)
{
    uint32_t crc = 0xFFFFFFFFu;
    uint32_t i;
    for (i = 0; i < length; i++) {
        int bit;
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) {
            if (crc & 1u) {
                crc = (crc >> 1) ^ 0xEDB88320u;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

static uint32_t rd_le(const uint8_t *p)
{
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

mcub_status_t mcub_check(const uint8_t *image, uint32_t image_len,
                         uint32_t expect_soc, uint32_t app_base,
                         uint32_t app_limit, mcub_view_t *out)
{
    uint32_t magic, entry, load, length, version, soc_id, flags, expect_crc, got;
    if (image == 0 || out == 0) {
        return MCUB_ERR_TRUNCATED;
    }
    if (image_len < MCUB_HEADER) {
        return MCUB_ERR_TRUNCATED;
    }
    magic = rd_le(image + 0);
    entry = rd_le(image + 4);
    load = rd_le(image + 8);
    length = rd_le(image + 12);
    version = rd_le(image + 16);
    soc_id = rd_le(image + 20);
    flags = rd_le(image + 24);
    expect_crc = rd_le(image + 28);
    if (magic != MCUB_MAGIC) {
        return MCUB_ERR_MAGIC;
    }
    if (version != MCUB_VERSION) {
        return MCUB_ERR_VERSION;
    }
    if (soc_id != expect_soc) {
        return MCUB_ERR_SOC;
    }
    if ((flags & MCUB_FLAG_CRC) == 0u) {
        return MCUB_ERR_FLAGS;
    }
    if (length == 0u || (length & 3u) != 0u || length > app_limit) {
        return MCUB_ERR_SIZE;
    }
    if (image_len < MCUB_HEADER + length) {
        return MCUB_ERR_TRUNCATED;
    }
    if (load < app_base || load >= (app_base + app_limit) ||
        length > (app_base + app_limit) - load) {
        return MCUB_ERR_RANGE;
    }
    if ((entry & 3u) != 0u || entry < load || entry >= load + length) {
        return MCUB_ERR_ENTRY;
    }
    got = mcub_crc32(image + MCUB_HEADER, length);
    if (got != expect_crc) {
        return MCUB_ERR_CRC;
    }
    out->entry = entry;
    out->load = load;
    out->length = length;
    out->crc32 = got;
    return MCUB_OK;
}

const char *mcub_status_text(mcub_status_t status)
{
    switch (status) {
    case MCUB_OK:            return "BOOT: Jumping to application";
    case MCUB_ERR_MAGIC:     return "BOOT: Invalid firmware header";
    case MCUB_ERR_VERSION:   return "BOOT: Invalid firmware header";
    case MCUB_ERR_FLAGS:     return "BOOT: Invalid firmware header";
    case MCUB_ERR_TRUNCATED: return "BOOT: Invalid firmware header";
    case MCUB_ERR_SOC:       return "BOOT: Unsupported SoC";
    case MCUB_ERR_SIZE:      return "BOOT: Firmware exceeds SRAM";
    case MCUB_ERR_RANGE:     return "BOOT: Firmware exceeds SRAM";
    case MCUB_ERR_ENTRY:     return "BOOT: Invalid firmware header";
    case MCUB_ERR_CRC:       return "BOOT: CRC mismatch";
    default:                 return "BOOT: Invalid firmware header";
    }
}

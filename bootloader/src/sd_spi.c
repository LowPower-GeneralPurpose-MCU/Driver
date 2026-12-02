#include "sd_spi.h"
#include "sd_cmd.h"
#include "soc.h"

#define SD_NCR_MAX   16u
#define SD_TOKEN_MAX 200000u
#define SD_READY_MAX 2000u

static soc_status_t xfer(uint8_t tx, uint8_t *rx)
{
    return soc_spi_transfer(tx, rx);
}

static soc_status_t clocks(uint32_t count)
{
    uint32_t i;
    for (i = 0; i < count; i++) {
        soc_status_t status = xfer(0xFFu, 0);
        if (status != SOC_OK) {
            return status;
        }
    }
    return SOC_OK;
}

static soc_status_t command(uint8_t index, uint32_t arg, uint8_t *r1)
{
    uint8_t frame[6];
    uint32_t i;
    soc_status_t status;
    sd_build_cmd(index, arg, frame);
    status = soc_spi_cs(1);
    if (status != SOC_OK) {
        return status;
    }
    status = xfer(0xFFu, 0);
    if (status != SOC_OK) {
        return status;
    }
    for (i = 0; i < 6u; i++) {
        status = xfer(frame[i], 0);
        if (status != SOC_OK) {
            return status;
        }
    }
    for (i = 0; i < SD_NCR_MAX; i++) {
        uint8_t byte = 0xFFu;
        status = xfer(0xFFu, &byte);
        if (status != SOC_OK) {
            return status;
        }
        if ((byte & 0x80u) == 0u) {
            *r1 = byte;
            return SOC_OK;
        }
    }
    return SOC_ERR_TIMEOUT;
}

static void release(void)
{
    soc_spi_cs(0);
    (void)xfer(0xFFu, 0);
}

soc_status_t sd_init(sd_card_t *card)
{
    uint8_t r1 = 0xFFu;
    uint8_t tail[4];
    uint32_t tries;
    soc_status_t status;
    if (card == 0) {
        return SOC_ERR_ARG;
    }
    card->sdhc = 0;
    status = soc_spi_init(SOC_SPI_IDENT_HZ);
    if (status != SOC_OK) {
        return status;
    }
    status = soc_spi_cs(0);
    if (status != SOC_OK) {
        return status;
    }
    status = clocks(10u);
    if (status != SOC_OK) {
        return status;
    }

    status = command(SD_CMD0, 0u, &r1);
    release();
    if (status != SOC_OK) {
        return status;
    }
    if (r1 != SD_R1_IDLE) {
        return SOC_ERR_IO;
    }

    status = command(SD_CMD8, 0x000001AAu, &r1);
    if (status != SOC_OK) {
        release();
        return status;
    }
    if (r1 != SD_R1_IDLE) {
        release();
        return SOC_ERR_IO;
    }
    for (tries = 0; tries < 4u; tries++) {
        status = xfer(0xFFu, &tail[tries]);
        if (status != SOC_OK) {
            release();
            return status;
        }
    }
    release();
    if (tail[2] != 0x01u || tail[3] != 0xAAu) {
        return SOC_ERR_IO;
    }

    for (tries = 0; tries < SD_READY_MAX; tries++) {
        status = command(SD_CMD55, 0u, &r1);
        release();
        if (status != SOC_OK) {
            return status;
        }
        status = command(SD_CMD41, 0x40000000u, &r1);
        release();
        if (status != SOC_OK) {
            return status;
        }
        if (r1 == 0u) {
            break;
        }
        if ((r1 & SD_R1_ILLEGAL) != 0u) {
            return SOC_ERR_IO;
        }
    }
    if (r1 != 0u) {
        return SOC_ERR_TIMEOUT;
    }

    status = command(SD_CMD58, 0u, &r1);
    if (status != SOC_OK) {
        release();
        return status;
    }
    for (tries = 0; tries < 4u; tries++) {
        status = xfer(0xFFu, &tail[tries]);
        if (status != SOC_OK) {
            release();
            return status;
        }
    }
    release();
    if (r1 != 0u) {
        return SOC_ERR_IO;
    }
    /* CCS is OCR bit 30, which is bit 6 of the first OCR byte. */
    card->sdhc = (tail[0] & 0x40u) ? 1 : 0;
    if (!card->sdhc) {
        status = command(SD_CMD16, SD_BLOCK, &r1);
        release();
        if (status != SOC_OK) {
            return status;
        }
        if (r1 != 0u) {
            return SOC_ERR_IO;
        }
    }
    return soc_spi_init(SOC_SPI_DATA_HZ);
}

soc_status_t sd_read_block(const sd_card_t *card, uint32_t lba, uint8_t data[512])
{
    uint32_t addr;
    uint32_t i;
    uint8_t r1 = 0xFFu;
    uint8_t token = 0xFFu;
    soc_status_t status;
    if (card == 0 || data == 0) {
        return SOC_ERR_ARG;
    }
    addr = card->sdhc ? lba : (lba * SD_BLOCK);
    status = command(SD_CMD17, addr, &r1);
    if (status != SOC_OK) {
        release();
        return status;
    }
    if (r1 != 0u) {
        release();
        return SOC_ERR_IO;
    }
    for (i = 0; i < SD_TOKEN_MAX; i++) {
        status = xfer(0xFFu, &token);
        if (status != SOC_OK) {
            release();
            return status;
        }
        if (token == SD_TOKEN_DATA) {
            break;
        }
        if ((token & 0xF0u) == 0u && token != 0xFFu) {
            release();
            return SOC_ERR_IO;
        }
    }
    if (token != SD_TOKEN_DATA) {
        release();
        return SOC_ERR_TIMEOUT;
    }
    for (i = 0; i < SD_BLOCK; i++) {
        status = xfer(0xFFu, &data[i]);
        if (status != SOC_OK) {
            release();
            return status;
        }
    }
    (void)xfer(0xFFu, 0);
    (void)xfer(0xFFu, 0);
    release();
    return SOC_OK;
}

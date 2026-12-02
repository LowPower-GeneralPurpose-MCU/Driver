#include "soc.h"
#include "mcub.h"
#include "sd_spi.h"

_Static_assert(SOC_STAGE_BASE + SOC_STAGE_LIMIT <= SOC_LOADER_RAM,
               "staging buffer overlaps loader RAM");
_Static_assert(((SOC_APP_LIMIT + 64u + 511u) / 512u) * 512u <= SOC_STAGE_LIMIT,
               "maximum firmware image does not fit the staging buffer");

static void fail(const char *text)
{
    soc_uart_write("\r\n");
    soc_uart_write(text);
    soc_uart_write("\r\n");
    for (;;) {
    }
}

static void copy_words(uint8_t *dst, const uint8_t *src, uint32_t length)
{
    uint32_t i;
    for (i = 0; i < length; i += 4u) {
        uint32_t word = (uint32_t)src[i]
                      | ((uint32_t)src[i + 1u] << 8)
                      | ((uint32_t)src[i + 2u] << 16)
                      | ((uint32_t)src[i + 3u] << 24);
        *(volatile uint32_t *)(uintptr_t)(dst + i) = word;
    }
}

static void jump_to(uint32_t entry)
{
    /* fence.i is illegal on this core (control_unit.v, funct3 == 001).
     * fence waits until the write-through store buffer has reached SRAM.
     * The application addresses have not been fetched, so the I-cache
     * cannot hold a stale line for them after a cold reset. */
    __asm__ volatile ("fence" ::: "memory");
    __asm__ volatile ("jr %0" :: "r"(entry));
    __builtin_unreachable();
}

int main(void)
{
    sd_card_t card;
    mcub_view_t view;
    mcub_status_t checked;
    uint8_t *image;
    uint32_t lba;
    uint32_t got;
    uint32_t need;
    soc_status_t status;

    soc_init();
    soc_uart_write("\r\nBOOT: SD loader\r\n");

    status = sd_init(&card);
    if (status != SOC_OK) {
        fail("BOOT: SD initialization failed");
    }

    image = (uint8_t *)(uintptr_t)SOC_STAGE_BASE;
    need = 1u;
    got = 0u;
    for (lba = 0; lba < need; lba++) {
        if ((lba + 1u) * 512u > SOC_STAGE_LIMIT) {
            fail("BOOT: Firmware exceeds SRAM");
        }
        status = sd_read_block(&card, SOC_BOOT_LBA + lba, image + lba * 512u);
        if (status != SOC_OK) {
            fail("BOOT: SD read failed");
        }
        got += 512u;
        if (lba == 0u) {
            uint32_t length = (uint32_t)image[12]
                            | ((uint32_t)image[13] << 8)
                            | ((uint32_t)image[14] << 16)
                            | ((uint32_t)image[15] << 24);
            if (length > SOC_APP_LIMIT) {
                fail("BOOT: Firmware exceeds SRAM");
            }
            need = (MCUB_HEADER + length + 511u) / 512u;
            if (need == 0u) {
                need = 1u;
            }
        }
    }
    (void)got;

    checked = mcub_check(image, need * 512u, SOC_ID, SOC_APP_BASE, SOC_APP_LIMIT, &view);
    if (checked != MCUB_OK) {
        fail(mcub_status_text(checked));
    }
    copy_words((uint8_t *)(uintptr_t)view.load, image + MCUB_HEADER, view.length);
    soc_uart_write(mcub_status_text(MCUB_OK));
    soc_uart_write("\r\n");
    jump_to(view.entry);
    return 0;
}

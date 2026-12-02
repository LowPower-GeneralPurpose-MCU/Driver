#include "soc.h"
#include "soc_mmio.h"

static uint32_t spi_timeout_cycles(void)
{
    /* One byte at the identification clock is far below this budget. */
    return SOC_CLK_HZ / 50u;
}

soc_status_t soc_spi_init(uint32_t clock_hz)
{
    uint32_t half;
    uint32_t div;
    if (clock_hz == 0u || clock_hz > (SOC_CLK_HZ / 2u)) {
        return SOC_ERR_ARG;
    }
    SOC_SYSCON_GATE = SOC_SYSCON_GATE | SOC_CLK_SPI;
    soc_pinmux_set(SOC_SPI_SCK_PIN, 1u);
    soc_pinmux_set(SOC_SPI_MOSI_PIN, 1u);
    soc_pinmux_set(SOC_SPI_MISO_PIN, 1u);
    soc_pinmux_set(SOC_SPI_CS_PIN, 1u);
    /* SCLK = clk / (2 * (DIV + 1)). Mode 0: CPOL=0, CPHA=0. */
    half = SOC_CLK_HZ / (2u * clock_hz);
    if (half == 0u) {
        half = 1u;
    }
    div = half - 1u;
    SOC_SPI_CTRL = 0u;
    SOC_SPI_DIV = div;
    SOC_SPI_CS = 1u;
    SOC_SPI_STATUS = SOC_SPI_DONE;
    return SOC_OK;
}

soc_status_t soc_spi_cs(uint32_t asserted)
{
    SOC_SPI_CS = asserted ? 0u : 1u;
    return SOC_OK;
}

soc_status_t soc_spi_transfer(uint8_t tx, uint8_t *rx)
{
    uint32_t start = soc_cycle();
    uint32_t budget = spi_timeout_cycles();
    while (SOC_SPI_STATUS & SOC_SPI_BUSY) {
        if ((soc_cycle() - start) > budget) {
            return SOC_ERR_TIMEOUT;
        }
    }
    SOC_SPI_STATUS = SOC_SPI_DONE;
    SOC_SPI_TX = tx;
    start = soc_cycle();
    while ((SOC_SPI_STATUS & SOC_SPI_DONE) == 0u) {
        if ((soc_cycle() - start) > budget) {
            return SOC_ERR_TIMEOUT;
        }
    }
    if (rx != 0) {
        *rx = (uint8_t)(SOC_SPI_RX & 0xFFu);
    } else {
        (void)SOC_SPI_RX;
    }
    return SOC_OK;
}

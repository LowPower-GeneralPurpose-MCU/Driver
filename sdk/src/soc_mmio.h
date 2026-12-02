#ifndef SOC_MMIO_H
#define SOC_MMIO_H

/* Internal register map. Application sources must not include this file.
 * Addresses match inc/soc_hw.h and the APB interconnect. */

#include <stdint.h>
#include "board_config.h"

#define SOC_REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

#define SOC_UART_BASE     0x40000000u
#define SOC_GPIO_BASE     0x40001000u
#define SOC_SPI_BASE      0x40003000u
#define SOC_SYSCON_GATE   SOC_REG32(0x40007004u)
#define SOC_PINMUX_AFSEL0 SOC_REG32(0x40020000u)
#define SOC_PINMUX_AFSEL1 SOC_REG32(0x40020004u)
#define SOC_MTIME_LO      SOC_REG32(0x0200BFF8u)
#define SOC_MTIME_HI      SOC_REG32(0x0200BFFCu)

#define SOC_UART_CLK_DIV  SOC_REG32(SOC_UART_BASE + 0x00u)
#define SOC_UART_TX       SOC_REG32(SOC_UART_BASE + 0x04u)
#define SOC_UART_RX       SOC_REG32(SOC_UART_BASE + 0x08u)
#define SOC_UART_STATUS   SOC_REG32(SOC_UART_BASE + 0x0Cu)
#define SOC_UART_TX_FULL  (1u << 2)
#define SOC_UART_RX_EMPTY (1u << 3)

#define SOC_GPIO_IN       SOC_REG32(SOC_GPIO_BASE + 0x00u)
#define SOC_GPIO_OUT      SOC_REG32(SOC_GPIO_BASE + 0x04u)
#define SOC_GPIO_DIR      SOC_REG32(SOC_GPIO_BASE + 0x08u)

#define SOC_SPI_CTRL      SOC_REG32(SOC_SPI_BASE + 0x00u)
#define SOC_SPI_CS        SOC_REG32(SOC_SPI_BASE + 0x04u)
#define SOC_SPI_DIV       SOC_REG32(SOC_SPI_BASE + 0x08u)
#define SOC_SPI_TX        SOC_REG32(SOC_SPI_BASE + 0x0Cu)
#define SOC_SPI_RX        SOC_REG32(SOC_SPI_BASE + 0x10u)
#define SOC_SPI_STATUS    SOC_REG32(SOC_SPI_BASE + 0x14u)
#define SOC_SPI_BUSY      (1u << 0)
#define SOC_SPI_DONE      (1u << 1)
#define SOC_SPI_TX_FULL   (1u << 2)
#define SOC_SPI_RX_EMPTY  (1u << 3)

#define SOC_CLK_UART      (1u << 1)
#define SOC_CLK_SPI       (1u << 2)
#define SOC_CLK_GPIO      (1u << 4)

static inline void soc_pinmux_set(uint32_t pad, uint32_t af)
{
    volatile uint32_t *reg = (pad < 16u) ? &SOC_PINMUX_AFSEL0 : &SOC_PINMUX_AFSEL1;
    uint32_t shift = (pad & 15u) * 2u;
    uint32_t value = *reg;
    value &= ~(3u << shift);
    value |= (af & 3u) << shift;
    *reg = value;
}

static inline uint32_t soc_cycle(void)
{
    uint32_t value;
    __asm__ volatile ("csrr %0, cycle" : "=r"(value));
    return value;
}

#endif

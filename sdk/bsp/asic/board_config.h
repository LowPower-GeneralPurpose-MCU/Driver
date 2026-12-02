#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/* ASIC BSP. top_soc comments and inc/soc_config.h use a 250 MHz clk.
 * This is not the KV260 FPGA image. The loader rejects a mismatched SOC_ID. */
#define SOC_BOARD_ASIC    1
#define SOC_BOARD_NAME    "asic"
#define SOC_CLK_HZ        250000000u
#define SOC_RTC_HZ        32768u
#define SOC_UART_BAUD     115200u

/* 'ASIC' */
#define SOC_ID            0x41534943u

#define SOC_LED_PIN       15u
#define SOC_BUTTON_PIN    14u
#define SOC_SPI_SCK_PIN   4u
#define SOC_SPI_MOSI_PIN  5u
#define SOC_SPI_MISO_PIN  6u
#define SOC_SPI_CS_PIN    7u

#define SOC_APP_BASE      0x20000000u
#define SOC_APP_LIMIT     0x0001C000u
#define SOC_STACK_TOP     0x20020000u

#define SOC_STAGE_BASE    0x20020000u
#define SOC_STAGE_LIMIT   0x0001C200u
#define SOC_LOADER_RAM    0x2003E000u
#define SOC_LOADER_STACK  0x20040000u

#define SOC_BOOT_LBA      64u
#define SOC_BOOT_MAGIC    0x4255434Du
#define SOC_BOOT_VERSION  2u

#define SOC_SPI_IDENT_HZ  400000u
#define SOC_SPI_DATA_HZ   8000000u

#endif

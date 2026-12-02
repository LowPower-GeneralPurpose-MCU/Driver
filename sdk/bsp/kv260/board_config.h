#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/* KV260 programmable-logic SoC. Clock matches kv260/fw and kv260_top. */
#define SOC_BOARD_KV260   1
#define SOC_BOARD_NAME    "kv260"
#define SOC_CLK_HZ        50000000u
#define SOC_RTC_HZ        32768u
#define SOC_UART_BAUD     115200u

/* 'KV26' little-endian. Checked by the SD loader. */
#define SOC_ID            0x4B563236u

#define SOC_LED_PIN       2u
#define SOC_BUTTON_PIN    3u
#define SOC_SPI_SCK_PIN   4u
#define SOC_SPI_MOSI_PIN  5u
#define SOC_SPI_MISO_PIN  6u
#define SOC_SPI_CS_PIN    7u

/* Cacheable SRAM application window. The top 16 KiB is the application stack. */
#define SOC_APP_BASE      0x20000000u
#define SOC_APP_LIMIT     0x0001C000u
#define SOC_STACK_TOP     0x20020000u

/* Uncached half. The loader stages whole 512-byte sectors here. A 112 KiB
 * payload plus the 64-byte header occupies 225 sectors (115200 bytes), which
 * still ends below the loader's own RAM. */
#define SOC_STAGE_BASE    0x20020000u
#define SOC_STAGE_LIMIT   0x0001C200u
#define SOC_LOADER_RAM    0x2003E000u
#define SOC_LOADER_STACK  0x20040000u

#define SOC_BOOT_LBA      64u
#define SOC_BOOT_MAGIC    0x4255434Du
#define SOC_BOOT_VERSION  2u

#define SOC_SPI_IDENT_HZ  400000u
#define SOC_SPI_DATA_HZ   2000000u

#endif

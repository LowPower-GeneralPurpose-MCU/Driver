#ifndef SOC_H
#define SOC_H

#include <stdint.h>
#include "soc_status.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOC_GPIO_INPUT  0u
#define SOC_GPIO_OUTPUT 1u

/* Alternate functions implemented by apb_pinmux.v. A pad only accepts the
 * functions listed for it. SOC_PIN_GPIO selects AF 0. */
#define SOC_PIN_GPIO      0u
#define SOC_PIN_UART0_TX  1u
#define SOC_PIN_UART0_RX  2u
#define SOC_PIN_UART1_TX  3u
#define SOC_PIN_UART1_RX  4u
#define SOC_PIN_SPI_SCK   5u
#define SOC_PIN_SPI_MOSI  6u
#define SOC_PIN_SPI_MISO  7u
#define SOC_PIN_SPI_CS    8u
#define SOC_PIN_I2C_SCL   9u
#define SOC_PIN_I2C_SDA   10u
#define SOC_PIN_PWM       11u
#define SOC_PIN_TIM0_CH0  12u
#define SOC_PIN_TIM0_CH1  13u
#define SOC_PIN_TIM0_CH2  14u
#define SOC_PIN_TIM0_CH3  15u
#define SOC_PIN_TIM1_CH0  16u
#define SOC_PIN_TIM1_CH1  17u
#define SOC_PIN_TIM1_CH2  18u
#define SOC_PIN_TIM1_CH3  19u

soc_status_t soc_init(void);
uint32_t soc_clock_hz(void);
soc_status_t soc_pin_config(uint32_t pin, uint32_t function);

soc_status_t soc_uart_write(const char *text);
soc_status_t soc_uart_write_n(const uint8_t *data, uint32_t length);

soc_status_t soc_gpio_config(uint32_t pin, uint32_t mode);
soc_status_t soc_gpio_write(uint32_t pin, uint32_t level);
soc_status_t soc_gpio_toggle(uint32_t pin);
soc_status_t soc_gpio_read(uint32_t pin, uint32_t *level);

void soc_delay_ms(uint32_t ms);

soc_status_t soc_spi_init(uint32_t clock_hz);
/* Nonzero asserted drives CS low. Zero releases the card. */
soc_status_t soc_spi_cs(uint32_t asserted);
soc_status_t soc_spi_transfer(uint8_t tx, uint8_t *rx);

void soc_trap_report(uint32_t mcause, uint32_t mepc, uint32_t mtval);

#ifdef __cplusplus
}
#endif

#endif

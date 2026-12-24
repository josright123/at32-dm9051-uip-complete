#ifndef DM9051_PORT_H
#define DM9051_PORT_H

#include <stdint.h>

/* MCU-specific hhal_* contract used by common HAL and selected port drivers. */
/* Transport, reset, and interrupt control. */
const char *hhal_transport_info(int index);
void hhal_transport_configure_speed(void);
uint32_t hhal_transport_busclk(void);
uint32_t hhal_transport_divclk(void);
void hhal_transport_print_speed(void);
void hhal_transport_initialize(void);
void hhal_rst_initialize(void);
void hhal_rst_hi(void);
void hhal_rst_lo(void);
uint32_t hhal_interrupt_initialize(void);
void hhal_interrupt_enable(void);
void hhal_disable_mcu_irq(void);
char *hhal_int_info(int idx);
void hhal_interrupt_service_complete(uint32_t exint_line);
void hhal_interrupt_event_clear(uint32_t exint_line);
int hhal_interrupt_event_take(uint32_t exint_line);

/* SPI transaction primitives. */
void hhal_spi_cs_low(void);
void hhal_spi_cs_high(void);
uint8_t hhal_spi_transfer_byte(uint8_t tx_data);
void hhal_spi_transfer_buffer(uint8_t *rx, const uint8_t *tx, uint16_t len);

/* Hardware and software timing services. */
void hhal_hw_delay_init(void);
void hhal_hw_delay_us(uint32_t nus);
void hhal_hw_delay_ms(uint16_t nms);

#define DRIVER_INCREASE_MODE_CARDI_RATIO 32
#define DRIVER_INCREASE_MODE_SAMPLE_COUNT 2000
#define DRIVER_INCREASE_MODE_CARDINALITY \
	(DRIVER_INCREASE_MODE_CARDI_RATIO * DRIVER_INCREASE_MODE_SAMPLE_COUNT)

#define HHAL_SW_TICK_COUNT hhal_sw_tickcount
uint32_t hhal_sw_tickcount(void);
//#define HHAL_SW_DELAY_PRESET	hhal_sw_delay_preset
//#define HHAL_SW_DELAY_SETUP		hhal_sw_delay_setup
//#define HHAL_SW_DELAY_US		hhal_sw_delay_us
//#define HHAL_SW_DELAY_MS		hhal_sw_delay_ms
void hhal_sw_delay_init(void);
void hhal_sw_delay_preset(void);
void hhal_sw_delay_setup(void);
void hhal_sw_delay_us(uint32_t nus);
void hhal_sw_delay_ms(uint16_t nms);

/* Board tick and output services. */
void hhal_board_mstick_handler(uint32_t period_ms);
uint32_t hhal_board_mstick(void);

/* Shared logging services currently provided by the HAL implementation. */
void hal_drv_print(const char *format, ...);
void hal_null_print(const char *format, ...);

#endif

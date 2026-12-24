#ifndef DM9051_HAL_H
#define DM9051_HAL_H

/* Generic DM9051 HAL contract and shared HAL services. */

#include <stdint.h>

typedef enum {
	HAL_TRANSPORT_INFO_INSTANCE = 0,
	HAL_TRANSPORT_INFO_PINS,
	HAL_TRANSPORT_INFO_TYPE,
	HAL_TRANSPORT_INFO_LABEL
} hal_transport_info_idx_t;

/* Platform lifecycle and register/data access. */
void hal_platform_initialize(void);
void hal_platform_reset(void);

uint8_t hal_read_register(uint8_t reg);
void hal_write_register(uint8_t reg, uint8_t value);
void hal_read_data(uint8_t *buffer, uint16_t length);
void hal_write_data(const uint8_t *buffer, uint16_t length);

/* Transport information and configuration. */
const char *hal_transport_info(uint8_t index);
void hal_transport_configure_speed(void);
uint32_t hal_transport_busclk(void);
uint32_t hal_transport_divclk(void);
void hal_transport_print_speed(void);

/* Interrupt and timing services. */
void hal_active_interrupt_info(void);
int hal_interrupt_event_take(void);
void hal_interrupt_event_clear(void);
void hal_interrupt_service_complete(void);
void hal_interrupt_enable(void);
void hal_sw_delay_init(void);
void hal_sw_delay_us(uint32_t nus);
void hal_sw_delay_ms(uint16_t nms);

/* Print services. */
void hal_drv_print(const char *format, ...);
void hal_null_print(const char *format, ...);

#endif

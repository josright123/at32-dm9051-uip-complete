#ifndef DM9051_HAL_H
#define DM9051_HAL_H

/* Generic DM9051 HAL contract and shared HAL services. */

#include <stdint.h>

/* Build-time HAL policy shared with platform implementations. */
#define APP_MCU_HW_DELAY	0	//0/1	//optional, for if MCU not support!
#define APP_HHAL_SW_TICKS	1	//definitely, backup solution support. (don't eliminate)

typedef enum {
	HAL_TRANSPORT_INFO_INSTANCE = 0,
	HAL_TRANSPORT_INFO_PINS,
	HAL_TRANSPORT_INFO_TYPE,
	HAL_TRANSPORT_INFO_LABEL
} hal_transport_info_idx_t;

char *hal_get_dm9051_date(void);
char *hal_get_dm9051_release_num(void);

/* Platform lifecycle and register/data access. */
void hal_platform_initialize(void);
void hal_platform_reset(void);

uint8_t hal_read_register(uint8_t reg);
void hal_write_register(uint8_t reg, uint8_t value);
void hal_read_data(uint8_t *buffer, uint16_t length);
void hal_write_data(uint8_t *buffer, uint16_t length);

/* Transport information and configuration. */
const char *hal_transport_info(hal_transport_info_idx_t index);
void hal_transport_configure_speed(void);
uint32_t hal_transport_busclk(void);
uint32_t hal_transport_divclk(void);
void hal_transport_print_speed(void);

/* Interrupt and timing services. */
void hal_active_interrupt_info(void);
int hal_active_interrupt_mode(void);
const char *hal_active_interrupt_desc(void);
int hal_interrupt_event_take(void);
void hal_interrupt_event_clear(void);
void hal_interrupt_service_complete(void);
void hal_interrupt_enable(void);
void hal_delay_us(uint32_t nus);
void hal_delay_ms(uint16_t nms);
uint32_t hal_sw_tickcount(void);

#define HAL_MCU_DELAY_INIT()	hal_mcu_delay_init()  //hw_delay_init() //Delay_Init()
#define HAL_MCU_DELAY_MS(ms)	hal_mcu_delay_ms(ms)  //hw_delay_ms(ms) //Delay_Ms(ms)
void hal_mcu_delay_init(void);
void hal_mcu_delay_us(uint32_t nus);
void hal_mcu_delay_ms(uint16_t nms);

#define HAL_SW_COUNT_DELAY_PRESET()	hal_sw_count_delay_preset()
#define HAL_SW_COUNT_DELAY_INIT()	hal_sw_count_delay_init()
void hal_sw_count_delay_preset(void);
void hal_sw_count_delay_init(void);

void hal_board_mstick_handler(uint32_t period_ms);
uint32_t hal_board_mstick(void);

/* Shared logging services currently provided by the HAL implementation. */
void hal_print(const char *format, ...);
void null_hal_print(const char *format, ...);
void DM9051_LOG(const char *format, ...);

#endif

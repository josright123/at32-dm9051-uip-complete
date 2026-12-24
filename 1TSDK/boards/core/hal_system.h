#ifndef __HAL_SYSTEM_H__
#define __HAL_SYSTEM_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void hal_systick_handler(void);
void hal_system_clock_config(void);
void hal_atcmd_rst(void);
//void hal_system_delay_init(void);
void hal_system_delay_ms(uint16_t nms);
void hal_board_mstick_handler(uint32_t period_ms);

//void hal_print(const char *format, ...);
#include "dm9051_port.h" //[TEMP]
#define hal_print hal_drv_print //[TEMP]

void hw_systick_10ms_init(void);
void hw_tmr_10ms_init(void);
void usart_debug_udp_print_setup(void);
void usart_at_command_trans_setup(void);

const char *hal_uart_at_trans_get_name(void);
void hal_uart_at_trans_init(uint32_t baudrate, uint8_t wordlen,
			    uint8_t parity, uint8_t stop);
void hal_uart_debug_init(uint32_t baudrate, uint16_t wordlen,
			 uint16_t parity, uint16_t stop);
void usart_at_command_trans_update(void);

void hal_uart_at_trans_write(const uint8_t *src, uint16_t len);
void hal_uart_at_trans_write_byte(uint8_t byte);
void hal_uart_debug_write_byte(uint8_t byte);
int16_t hal_uart_at_trans_try_read_byte(void);
int16_t hal_uart_debug_try_read_byte(void);

//void hal_usart_at_command_trans_init_std(uint32_t baudrate, uint8_t wordlen,
//					 uint8_t parity, uint8_t stop);
//void hal_usart_at_command_trans_init_dma(uint32_t baudrate, uint8_t wordlen,
//					 uint8_t parity, uint8_t stop);
//void hal_send_uart1_buf_std(const uint8_t *src, uint16_t len);
//void hal_send_uart1_buf_dma(const uint8_t *src, uint16_t len);
//void hal_send_uart2_buf_std(const uint8_t *src, uint16_t len);
//void hal_send_uart2_buf_dma(const uint8_t *src, uint16_t len);

void flash_start_erase_sector(uint32_t sect_addr);
uint8_t flash_erase_complete(void);
uint32_t flash_program_word(uint32_t addr, uint32_t data);
void flash_finiah_commit(void);
void flash_check_write_a_word(uint32_t erase, uint32_t sect_addr,
			      uint32_t word_addr, uint32_t next_data);

void hal_flash_erase_unit(uint32_t sect_addr);
void hal_flash_lock(void);
uint32_t hal_flash_program_word(uint32_t addr, uint32_t data);
uint8_t hal_flash_erase_complete(void);
void hal_flash_update_word_pair(uint32_t erase, uint32_t sect_addr,
				uint32_t word_addr, uint32_t next_data);

int SER_PutChar(int ch);
//#define hal_print printf //void hal_print(const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* __HAL_SYSTEM_H__ */

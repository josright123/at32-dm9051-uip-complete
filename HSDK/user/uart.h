#ifndef __UART_H__
#define __UART_H__
#include <stdint.h>

void hal_usart_at_command_trans_init_std(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);
void hal_uart_at_trans_write_byte(uint8_t byte);
void app_hal_print(const char *format, ...);

#endif

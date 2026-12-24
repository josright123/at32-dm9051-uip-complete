#ifndef __MH2203_BOARD_H
#define __MH2203_BOARD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

//void UART_Configuration(uint32_t bound, uint8_t wordlen, uint8_t parity, uint8_t stop);
void UART_CMD_Init_Update(uint32_t baud, uint16_t wordlen, uint16_t parity, uint16_t stop);

//void usart_debug_udp_print_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop); //2'
////void uart_pins_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop); //2'
//void usart_at_command_trans_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);

const char *usart_at_command_trans_name(void);

void CLK_Configuration_HSI_2030(void);
void null_printf(const char *format, ...);
//void atm_tx(char *head);
//void _u_send_uart2_buf(const uint8_t *src, uint16_t len);
//void atcmd_printf(const char *format, ...);
//void atcmd_send(uint8_t *buffer, uint16_t len);
void u2eth_rx_pop_pending(void);

#ifdef __cplusplus
}
#endif

#endif

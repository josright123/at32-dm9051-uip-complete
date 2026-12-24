/**
  **************************************************************************
  * @file     at32f403a_407_board.c
  * @version  v2.0.0
  * @date     2020-11-02
  * @brief    set of firmware functions to manage leds and push-button.
  *           initialize delay function.
  **************************************************************************
  *                       Copyright notice & Disclaimer
  *
  * The software Board Support Package (BSP) that is made available to
  * download from Artery official website is the copyrighted work of Artery.
  * Artery authorizes customers to use, copy, and distribute the BSP
  * software and its related documentation for the purpose of design and
  * development in conjunction with Artery microcontrollers. Use of the
  * software is governed by this copyright notice and the following disclaimer.
  *
  * THIS SOFTWARE IS PROVIDED ON "AS IS" BASIS WITHOUT WARRANTIES,
  * GUARANTEES OR REPRESENTATIONS OF ANY KIND. ARTERY EXPRESSLY DISCLAIMS,
  * TO THE FULLEST EXTENT PERMITTED BY LAW, ALL EXPRESS, IMPLIED OR
  * STATUTORY OR OTHER WARRANTIES, GUARANTEES OR REPRESENTATIONS,
  * INCLUDING BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY,
  * FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT.
  *
  **************************************************************************
  */
#include <stdarg.h> //#include <stdio.h>
#include <string.h>
#include "at32f403a_407_board.h"
#include "at32f403a_407_clock.h"
#include "uipopt.h"
#include "developer_conf.h"
#include "main_control.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "trans_level2.h"
#include "trans_strings.h"

#define AT_COMMAND_TRANS_USART_NAME			"USART1"

int16_t hal_uart_at_trans_try_read_byte(void)
{
	int16_t rcv;
	if(usart_flag_get(PINS_UART, USART_RDBF_FLAG) == RESET)
		return -1;
		
//	if(usart_flag_get(PINS_UART, USART_RDBF_FLAG) != RESET)
//	{
//		uint8_t c = usart_data_receive(PINS_UART);
//		u2eth_rx_isr_push_byte(c); //_handle_u2eth_usart2_u8(c);
//        usart_flag_clear(PINS_UART, USART_RDBF_FLAG);
//	}
	rcv = (uint8_t) usart_data_receive(PINS_UART);
	usart_flag_clear(PINS_UART, USART_RDBF_FLAG);
	return rcv;
}

int16_t hal_uart_debug_try_read_byte(void)
{
	int16_t rcv;
	if(usart_flag_get(TEST_UART_UART, USART_RDBF_FLAG) == RESET)
		return -1;
//	if(usart_flag_get(TEST_UART_UART, USART_RDBF_FLAG) != RESET)
//	{
//		//This USART is NO USED in "u2eth"
//		uint8_t data = usart_data_receive(TEST_UART_UART);
//        usart_flag_clear(TEST_UART_UART, USART_RDBF_FLAG);
//	}
	rcv = (uint8_t) usart_data_receive(TEST_UART_UART);
	usart_flag_clear(TEST_UART_UART, USART_RDBF_FLAG);
	return rcv;
}

void hal_uart_at_trans_write_byte(uint8_t byte)
{
	while(usart_flag_get(PINS_UART, USART_TDBE_FLAG) == RESET);
	usart_data_transmit(PINS_UART, (uint8_t)byte);
}

#if 1
void hal_uart_debug_write_byte(uint8_t byte)
{
	/* Temp: Can do connect TEST_UART_UART to print-out
	* no tx test_uart_uart,
	* because (1) May be No wire these pins, no need tx
	* because (2) May be initial to USART2(e.g.) not well complete, so hang here ! possible !
	*/
	while(usart_flag_get(TEST_UART_UART, USART_TDBE_FLAG) == RESET); //_PRINT_UART
	usart_data_transmit(TEST_UART_UART, byte); //_PRINT_UART
}
#endif

//#define hal_usart_at_command_trans_init_dma	hal_uart_at_trans_init
//#define hal_send_uart1_buf_dma				hal_uart_at_trans_write
#define hal_usart_at_command_trans_init_std	hal_uart_at_trans_init
#define hal_send_uart1_buf_std				hal_uart_at_trans_write

const char *hal_uart_at_trans_get_name(void)
{
	return AT_COMMAND_TRANS_USART_NAME; //parse_usart_name(PINS_UART);
}

void hal_usart_at_command_trans_init_std(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
{

////atm_print("Current baudrate %lu: supported values are "
////								"4800, 9600, 14400, 19200, 38400, 57600, "
////								"115200, 230400, 460800, 921600\r\n".
////void UART_Configuration(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//void usart_at_command_trans_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
  gpio_init_type gpio_init_struct;

#if defined (__GNUC__) && !defined (__clang__)
  setvbuf(stdout, NULL, _IONBF, 0); ...
#endif

  /* enable the uart and gpio clock */
  crm_periph_clock_enable(PINS_UART_CRM_CLK, TRUE);
  crm_periph_clock_enable(PINS_UART_TX_GPIO_CRM_CLK, TRUE);

  gpio_default_para_init(&gpio_init_struct);

  /* configure the uart tx pin */
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_init_struct.gpio_out_type  = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
  gpio_init_struct.gpio_pins = PINS_UART_TX_PIN;
  gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
  gpio_init(PINS_UART_TX_GPIO, &gpio_init_struct);

  /* configure the uart rx pin (PA10) */
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_init_struct.gpio_out_type  = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
  gpio_init_struct.gpio_pins = PINS_UART_RX_PIN;
  gpio_init_struct.gpio_pull = GPIO_PULL_UP;
  gpio_init(PINS_UART_RX_GPIO, &gpio_init_struct);

  /* enable PINS_UART NVIC interrupt */
  nvic_irq_enable(PINS_UART_IRQn, 0, 0);

  /* configure uart param */
  usart_init(PINS_UART, baudrate, (usart_data_bit_num_type) wordlen, (usart_stop_bit_num_type) stop);
  //usart_parity_selection_config(PINS_UART, USART_PARITY_NONE);
  usart_parity_selection_config(PINS_UART, (usart_parity_selection_type) parity);
  usart_transmitter_enable(PINS_UART, TRUE);
  usart_receiver_enable(PINS_UART, TRUE);

  /* enable usart1 receive interrupt */
  usart_interrupt_enable(PINS_UART, USART_RDBF_INT, TRUE);
  usart_enable(PINS_UART, TRUE);
	atm_print("\r\n");
	atm_print("\r\n");
	//atm_print("+@ (%s) debug && udp\r\n", parse_usart_name(TEST_UART_UART));
	atm_print("+@ [%s] at && trans\r\n", hal_uart_at_trans_get_name());
	atm_print("+@ [%s UART_CMD BAUD %lu]\r\n", hal_uart_at_trans_get_name(), baudrate);
//}
}

/* (No connect no Effect) TEST_UART_UART also as TEST_UART_UART
 * (No connect no Effect)
 */
int SER_PutChar(int ch)
{
	#if 1
	hal_uart_debug_write_byte(ch);
	#endif
	return ch;
}

void hal_uart_debug_init(uint32_t bound, uint16_t wordlen, uint16_t parity, uint16_t stop)
{
	
///**
//  * @brief  initialize uart
//  * @param  baudrate: uart baudrate
//  * @retval none
//  */
//void usart_debug_udp_print_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
  gpio_init_type gpio_init_struct;

  crm_periph_clock_enable(PRINT_UART_TX_GPIO_CRM_CLK, TRUE); //crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE); //GPIOB?
  gpio_default_para_init(&gpio_init_struct);
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_init_struct.gpio_out_type  = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
  gpio_init_struct.gpio_pins = PRINT_UART_TX_PIN; //GPIO_PINS_2; //usart2 tx: PA2
  gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
  gpio_init(GPIOA, &gpio_init_struct);
  gpio_init(PRINT_UART_TX_GPIO, &gpio_init_struct); //GPIOA

  /* configure the usart2 rx pin */
  gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
  gpio_init_struct.gpio_out_type  = GPIO_OUTPUT_PUSH_PULL;
  gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
  gpio_init_struct.gpio_pins = PRINT_UART_RX_PIN; //GPIO_PINS_3; //usart2 rx: PA3
  gpio_init_struct.gpio_pull = GPIO_PULL_UP;
  gpio_init(PRINT_UART_RX_GPIO, &gpio_init_struct); //GPIOA

  /* configure uart param */
  crm_periph_clock_enable(PRINT_UART_CRM_CLK, FALSE); //false first
  crm_periph_clock_enable(PRINT_UART_CRM_CLK, TRUE);  //TRUE

  /* enable the usart2 and gpio clock */
  nvic_irq_enable(PRINT_UART_IRQn, 0, 0);

  /* configure usart2 param */
  usart_init(TEST_UART_UART, bound, (usart_data_bit_num_type) wordlen, (usart_stop_bit_num_type) stop);
  //usart_parity_selection_config(PRINT_UART_IRQn_UART, USART_PARITY_NONE);
  usart_parity_selection_config(TEST_UART_UART, (usart_parity_selection_type) parity);
  usart_transmitter_enable(TEST_UART_UART, TRUE);
  usart_receiver_enable(TEST_UART_UART, TRUE);

  /* enable usart2 interrupt */
  usart_interrupt_enable(TEST_UART_UART, USART_RDBF_INT, TRUE);
  usart_enable(TEST_UART_UART, TRUE);
//}
}

static void u_writeuart2(char c)
{
	if (on_udp_print(c))
		return;

	hal_uart_at_trans_write_byte((uint8_t)c);
}

void hal_send_uart1_buf_std(const uint8_t *src, uint16_t len)
{
	uint16_t i;
	/* 輪詢路徑不需要中繼緩衝：uartTXbuf1 只有 DMA 路徑才配置，這裡直接從
	 * uip_buf 逐字元送出，省掉每包一次的 1472 bytes memcpy 與對應 RAM。 */
	for(i=0; i < len; i++){
		u_writeuart2(src[i]);	// direction depend on individual application! (only 'u_writeuart1' is trans from ETH to UART.)
	}
}

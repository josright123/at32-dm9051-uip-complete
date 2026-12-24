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

	rcv = (uint8_t) usart_data_receive(PINS_UART);
	usart_flag_clear(PINS_UART, USART_RDBF_FLAG);
	return rcv;
}

int16_t hal_uart_debug_try_read_byte(void)
{
	int16_t rcv;
	if(usart_flag_get(TEST_UART_UART, USART_RDBF_FLAG) == RESET)
		return -1;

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

/* USART TX DMA */
/* ---- ATCMD UART TX DMA（etherbridge.c 的 uart_tx() 走 DMA 傳送）----
 * F403a 的 AT command UART 是 USART1，USART1_TX 固定映射 DMA2_CHANNEL4
 * （F1 型 DMA request 表，與 DM9051 SPI1 用的 Ch2/Ch4~5 不衝突）。
 * 兩個 feature flag 開啟後，uart_tx() 以雙 buffer（uartTXbuf1/2）交替 memcpy，
 * 每次傳送重設 CMAR/CNDTR 後啟動 DMA、輪詢 TC flag 收尾。
 * 只影響本 port（F403a）；其餘 MCU 工程不含此 header，維持原輪詢路徑。 */
#ifndef ATCMD_USART_TX_DMA
#define ATCMD_USART_TX_DMA          /* uart_tx() 改走 USART2 TX DMA */
#endif //ATCMD_USART_TX_DMA

#if defined(ATCMD_USART_TX_DMA)
//#define hal_usart_at_command_trans_init_std	hal_uart_at_trans_init
//#define hal_send_uart1_buf_std				hal_uart_at_trans_write
  #define hal_usart_at_command_trans_init_dma	hal_uart_at_trans_init
	#define hal_send_uart1_buf_dma				hal_uart_at_trans_write
#endif

void hal_usart_at_command_trans_init_dma(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
{
//void usart_at_command_trans_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
	gpio_init_type gpio_init_struct;

#if defined (__GNUC__) && !defined (__clang__)
	setvbuf(stdout, NULL, _IONBF, 0);
#endif
	crm_periph_clock_enable(PINS_UART_CRM_CLK, TRUE);
	crm_periph_clock_enable(PINS_UART_TX_GPIO_CRM_CLK, TRUE);
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
	gpio_init_struct.gpio_pins = PINS_UART_TX_PIN;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init(PINS_UART_TX_GPIO, &gpio_init_struct);

	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pins = PINS_UART_RX_PIN;
	gpio_init_struct.gpio_pull = GPIO_PULL_UP;
	gpio_init(PINS_UART_RX_GPIO, &gpio_init_struct);

	nvic_irq_enable(PINS_UART_IRQn, 0, 0);
	usart_init(PINS_UART, baudrate, (usart_data_bit_num_type)wordlen,
		(usart_stop_bit_num_type)stop);
	usart_parity_selection_config(PINS_UART, (usart_parity_selection_type)parity);
	usart_transmitter_enable(PINS_UART, TRUE);
	usart_receiver_enable(PINS_UART, TRUE);
	usart_interrupt_enable(PINS_UART, USART_RDBF_INT, TRUE);
	usart_enable(PINS_UART, TRUE);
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
//void usart_debug_udp_print_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
//{
	gpio_init_type gpio_init_struct;

	crm_periph_clock_enable(PRINT_UART_TX_GPIO_CRM_CLK, TRUE);
	gpio_default_para_init(&gpio_init_struct);
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
	gpio_init_struct.gpio_pins = PRINT_UART_TX_PIN;
	gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
	gpio_init(GPIOA, &gpio_init_struct);
	gpio_init(PRINT_UART_TX_GPIO, &gpio_init_struct);

  /* configure the usart2 rx pin */
	gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
	gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
	gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
	gpio_init_struct.gpio_pins = PRINT_UART_RX_PIN;
	gpio_init_struct.gpio_pull = GPIO_PULL_UP;
	gpio_init(PRINT_UART_RX_GPIO, &gpio_init_struct);

  /* configure uart param */
	crm_periph_clock_enable(PRINT_UART_CRM_CLK, FALSE);
	crm_periph_clock_enable(PRINT_UART_CRM_CLK, TRUE);
	
  /* enable the usart2 and gpio clock */
	nvic_irq_enable(PRINT_UART_IRQn, 0, 0);
	
  /* configure usart2 param */
	usart_init(TEST_UART_UART, bound, (usart_data_bit_num_type)wordlen, (usart_stop_bit_num_type)stop);
  //usart_parity_selection_config(PRINT_UART_IRQn_UART, USART_PARITY_NONE);
	usart_parity_selection_config(TEST_UART_UART, (usart_parity_selection_type)parity);
	usart_transmitter_enable(TEST_UART_UART, TRUE);
	usart_receiver_enable(TEST_UART_UART, TRUE);
	
  /* enable usart2 interrupt */
	usart_interrupt_enable(TEST_UART_UART, USART_RDBF_INT, TRUE);
	usart_enable(TEST_UART_UART, TRUE);
//}
}

const char *hal_uart_at_trans_get_name(void)
{
	return AT_COMMAND_TRANS_USART_NAME; //parse_usart_name(PINS_UART);
}

#if 1
#define F403A_UART_TX_DMA_CHANNEL DMA2_CHANNEL4
#define F403A_UART_TX_DMA_FLEX_CHANNEL FLEX_CHANNEL4
#define F403A_UART_TX_DMA_DONE DMA2_FDT4_FLAG
#define F403A_UART_TX_DMA_ERROR DMA2_DTERR4_FLAG
#define F403A_UART_TX_DMA_CLEAR DMA2_GL4_FLAG

extern char *g_atcmd_udp_reply_ptr;

volatile uint32_t f403a_uart_dma_errors;
volatile uint32_t f403a_uart_dma_busy_drops;
static volatile uint8_t f403a_uart_dma_busy;

void hal_send_uart1_buf_dma(const uint8_t *src, uint16_t len) //'hal_uart_at_trans_write'
{
	uint8_t on_udp_buf_print(const uint8_t *src, uint16_t len);

	dma_init_type dma_config;
	uint32_t interrupt_state;

	if (len == 0)
		return;

	if (on_udp_buf_print(src, len))
		return;

	interrupt_state = __get_PRIMASK();
	__disable_irq();
	if (f403a_uart_dma_busy) {
		f403a_uart_dma_busy_drops++;
		__set_PRIMASK(interrupt_state);
		return;
	}
	f403a_uart_dma_busy = 1;
	__set_PRIMASK(interrupt_state);
	
	/* src未多一次buffer copy,
	 * src未確保 DMA 傳送期間 src 不被其他程式或中斷改寫。
	 * 相信不會有這個可能!
	 */
	/* F403a 目前的 DMA 設定是在每次傳送時完成； */
	crm_periph_clock_enable(CRM_DMA2_PERIPH_CLOCK, TRUE);
	dma_reset(F403A_UART_TX_DMA_CHANNEL);
	dma_flexible_config(DMA2, F403A_UART_TX_DMA_FLEX_CHANNEL,
		DMA_FLEXIBLE_UART1_TX);
	dma_default_para_init(&dma_config);
	dma_config.peripheral_base_addr = (uint32_t)&PINS_UART->dt;
	dma_config.memory_base_addr = (uint32_t)src;
	dma_config.direction = DMA_DIR_MEMORY_TO_PERIPHERAL;
	dma_config.buffer_size = len;
	dma_config.peripheral_inc_enable = FALSE;
	dma_config.memory_inc_enable = TRUE;
	dma_config.peripheral_data_width = DMA_PERIPHERAL_DATA_WIDTH_BYTE;
	dma_config.memory_data_width = DMA_MEMORY_DATA_WIDTH_BYTE;
	dma_config.loop_mode_enable = FALSE;
	dma_config.priority = DMA_PRIORITY_HIGH;
	dma_init(F403A_UART_TX_DMA_CHANNEL, &dma_config);
	dma_flag_clear(F403A_UART_TX_DMA_CLEAR);
	usart_dma_transmitter_enable(PINS_UART, TRUE);
	dma_channel_enable(F403A_UART_TX_DMA_CHANNEL, TRUE);

	while (dma_flag_get(F403A_UART_TX_DMA_DONE) == RESET &&
		dma_flag_get(F403A_UART_TX_DMA_ERROR) == RESET)
		;
	if (dma_flag_get(F403A_UART_TX_DMA_ERROR) != RESET)
		f403a_uart_dma_errors++;
	dma_channel_enable(F403A_UART_TX_DMA_CHANNEL, FALSE);
	usart_dma_transmitter_enable(PINS_UART, FALSE);
	dma_flag_clear(F403A_UART_TX_DMA_CLEAR);
	while (usart_flag_get(PINS_UART, USART_TDC_FLAG) == RESET)
		;
	f403a_uart_dma_busy = 0;
}
#endif

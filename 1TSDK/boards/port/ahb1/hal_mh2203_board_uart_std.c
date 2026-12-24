#include <stdio.h>
#include "mh22xx.h"
#include "uipopt.h"
#include "developer_conf.h"
#include "main_control.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "trans_level2.h"
#include "trans_strings.h"

#include <stdarg.h>
#include <string.h>

#define AT32_CMD_USART						USART2 // at cmd usaet interface
#define AT_COMMAND_TRANS_USART_NAME			"USART2"
#define AT32_DBG_UDP_USART					USART3 // not used
#define AT_DBG_UDP_USART_NAME				"USART3" // not used

int16_t hal_uart_at_trans_try_read_byte(void)
{
	if (USART_GetITStatus(AT32_CMD_USART, USART_IT_RXNE) == RESET)
		return -1;

	return (uint8_t)USART_ReceiveData(AT32_CMD_USART);
}

int16_t hal_uart_debug_try_read_byte(void)
{
	if (USART_GetITStatus(AT32_DBG_UDP_USART, USART_IT_RXNE) == RESET)
		return -1;

	return (uint8_t)USART_ReceiveData(AT32_DBG_UDP_USART);
}

void hal_uart_at_trans_write_byte(uint8_t byte)
{
	while (USART_GetFlagStatus(AT32_CMD_USART, USART_FLAG_TXE) == RESET) {
	}
	USART_SendData(AT32_CMD_USART, byte);
}

#if 1
void hal_uart_debug_write_byte(uint8_t byte)
{
	/* Temp: No connected USART3 wires in mh2203 board.
	* no tx test_uart_uart,
	* because (1) May be No wire these pins, no need tx
	* because (2) May be initial to USART2(e.g.) not well complete, so hang here ! possible !
	*/
	//while(!USART_GetFlagStatus(USART3, USART_FLAG_TC));
	while (USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET) {
	}
	USART_SendData(USART3, (uint8_t)byte);
}
#endif

#define hal_usart_at_command_trans_init_std	hal_uart_at_trans_init
#define hal_send_uart2_buf_std				hal_uart_at_trans_write

const char *hal_uart_at_trans_get_name(void)
{
	return AT_COMMAND_TRANS_USART_NAME; //parse_usart_name(AT32_CMD_USART);
}

/* "Current baudrate %lu: supported values are "
 *	"4800, 9600, 14400, 19200, 38400, 57600, "
 *	"115200, 230400, 460800, 921600\r\n". 
 */
void hal_usart_at_command_trans_init_std(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	// === USART2 Configuration (Retained for future use) ===
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* config */
	USART_InitStructure.USART_BaudRate = baudrate;
	USART_InitStructure.USART_WordLength = wordlen;
	USART_InitStructure.USART_StopBits = stop;
	USART_InitStructure.USART_Parity = parity;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	/* initialize */
	USART_Init(AT32_CMD_USART, &USART_InitStructure);
	USART_ITConfig(AT32_CMD_USART, USART_IT_RXNE, ENABLE);
	USART_Cmd(AT32_CMD_USART, ENABLE);

	/* nvic/interrupt */
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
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
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;

	// === USART3 Configuration (New Printf target) ===
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; // U3_TX
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11; // U3_RX
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	/* config */
	USART_InitStructure.USART_BaudRate = bound;
	USART_InitStructure.USART_WordLength = wordlen;
	USART_InitStructure.USART_StopBits = stop;
	USART_InitStructure.USART_Parity = parity;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	/* initialize */
	USART_Init(USART3, &USART_InitStructure);
	USART_Cmd(USART3, ENABLE);
//	atm_print("\r\n");
//	atm_print("\r\n");
//	atm_print("+@ (%s) debug && udp\r\n", parse_usart_name(PINS_UART));
//	atm_print("+@ [%s] at && trans\r\n", parse_usart_name(TEST_UART_UART));
//	atm_print("+@ [%s UART_CMD BAUD %lu]\r\n", parse_usart_name(TEST_UART_UART), baudrate);
}

static void u_writeuart2(char c)
{
	if (on_udp_print(c))
		return;

	hal_uart_at_trans_write_byte((uint8_t)c);
}

void hal_send_uart2_buf_std(const uint8_t *src, uint16_t len)
{
	uint16_t i;
	/* 輪詢路徑不需要中繼緩衝：uartTXbuf1 只有 DMA 路徑才配置，這裡直接從
	 * uip_buf 逐字元送出，省掉每包一次的 1472 bytes memcpy 與對應 RAM。 */

	if (len == 0)
		return;

	if (on_udp_buf_print(src, len))
		return;
		
	for(i=0; i < len; i++){
		u_writeuart2(src[i]);	// direction depend on individual application! (only 'u_writeuart1' is trans from ETH to UART.)
	}
}

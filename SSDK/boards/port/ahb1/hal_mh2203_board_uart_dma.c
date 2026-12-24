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

/* USART TX DMA */
/* ---- ATCMD UART TX DMA（etherbridge.c 的 uart_tx() 走 DMA 傳送）----
 * MH2203 的 AT command UART 是 USART2，USART2_TX 固定映射 DMA1 Channel7
 * （F1 型 DMA request 表，與 DM9051 SPI1 用的 Ch2/Ch4~5 不衝突）。
 * 兩個 feature flag 開啟後，uart_tx() 以雙 buffer（uartTXbuf1/2）交替 memcpy，
 * 每次傳送重設 CMAR/CNDTR 後啟動 DMA、輪詢 TC flag 收尾。
 * 只影響本 port（mh2203）；其餘 MCU 工程不含此 header，維持原輪詢路徑。 */
#ifndef ATCMD_USART_TX_DMA
#define ATCMD_USART_TX_DMA          /* uart_tx() 改走 USART2 TX DMA */
#endif //ATCMD_USART_TX_DMA

#include "mh22xx_rcc.h"
#include "mh22xx_dma.h"
#define ATCMD_USART_DMA_TX_Channel      DMA1_Channel7 //atcmd_uart_dma_tx_init/ _u_send_uart2_buf
#define AT32_CMD_USART_DMA_TX_TC_FLAG   DMA1_FLAG_TC7
#define AT32_CMD_USART_DMA_TX_GL_FLAG   DMA1_FLAG_GL7
uint8_t uartTXbuf1[TransData_Size]; // 1 length byte + 1 ID byte + 128 bytes payload

//#define hal_usart_at_command_trans_init_std	hal_uart_at_trans_init
//#define hal_send_uart2_buf_std				hal_uart_at_trans_write
#if defined(ATCMD_USART_TX_DMA)
#define hal_usart_at_command_trans_init_dma	hal_uart_at_trans_init
#define hal_send_uart2_buf_dma				hal_uart_at_trans_write
#endif

/* USART2 TX DMA（DMA1 Channel7）通道設定：peripheral 位址固定指向 USART2->DR，
 * memory increment、byte 寬度、normal mode。
 * 不在此 ENABLE channel、不開 DMA 中斷——每次傳送由 
 * etherbridge_u2eth_reformatted.c 的 _u_send_uart2_buf()
 * 設定 CMAR/CNDTR 後自行啟停，並輪詢 TC flag 收尾。 */
void atcmd_uart_dma_tx_init(USART_TypeDef* USARTx)
{
    DMA_InitTypeDef dma;

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    DMA_DeInit(ATCMD_USART_DMA_TX_Channel);
    dma.DMA_PeripheralBaseAddr = (uint32_t)&USARTx->DR;
    dma.DMA_MemoryBaseAddr = 0; /* 每次傳送由 uart_tx() 重設 CMAR */
    dma.DMA_DIR = DMA_DIR_PeripheralDST;
    dma.DMA_BufferSize = 0;
    dma.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    dma.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    dma.DMA_Mode = DMA_Mode_Normal;
    dma.DMA_Priority = DMA_Priority_High;
    dma.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(ATCMD_USART_DMA_TX_Channel, &dma);
}

const char *hal_uart_at_trans_get_name(void)
{
	return AT_COMMAND_TRANS_USART_NAME; //parse_usart_name(AT32_CMD_USART);
}

/* "Current baudrate %lu: supported values are "
 *	"4800, 9600, 14400, 19200, 38400, 57600, "
 *	"115200, 230400, 460800, 921600\r\n". 
 */
void hal_usart_at_command_trans_init_dma(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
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

	#if defined(ATCMD_USART_TX_DMA)
    atcmd_uart_dma_tx_init(AT32_CMD_USART);
	#endif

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

void hal_send_uart2_buf_dma(const uint8_t *src, uint16_t len)
{
	if (len == 0)
		return;

	if (on_udp_buf_print(src, len))
		return;

#ifdef ATCMD_UART_TX_DOUB_BUF
	if(Full_TXBuf_Now == BUF_NO0){ //如果 BUF1 空闲，将 DMA 接收数据赋值给 BUF1
		memcpy(uartTXbuf1, src, len);
		ATCMD_USART_DMA_TX_Channel->CMAR = (uint32_t)uartTXbuf1;
		Full_TXBuf_Now = BUF_NO1;
	}else{
		memcpy(uartTXbuf2, src, len);
		ATCMD_USART_DMA_TX_Channel->CMAR = (uint32_t)uartTXbuf2;
		Full_TXBuf_Now = BUF_NO0;
	}
	//Buf_Ok = TRUE;
#else
	/* 多一次buffer copy,
	 * 確保 DMA 傳送期間 src 不被其他程式或中斷改寫。
	 */
	memcpy(uartTXbuf1, src, len);
	/* [FIX] 原本這裡只 memcpy、不設 CMAR：atcmd_uart_dma_tx_init() 把
	 * DMA_MemoryBaseAddr 設成 0，漏設 CMAR 等於從位址 0 送出資料。
	 * mh2203/mh2030a 因為同時開 ATCMD_UART_TX_DOUB_BUF 走不到這條
	 * #else，f403a/f413 未開 _ATCMD_USART_TX_DMA 也走不到，此處純屬
	 * 潛在地雷，先行補上。 */
	ATCMD_USART_DMA_TX_Channel->CMAR = (uint32_t)uartTXbuf1;
#endif //ATCMD_UART_TX_DOUB_BUF

	ATCMD_USART_DMA_TX_Channel->CNDTR = len; //AT32_CMD_USART_DMA_TX_Channel->
	USART_DMACmd(AT32_CMD_USART, USART_DMAReq_Tx, ENABLE);//Enable DMA RX //,LEGACY_CMD_USART
	DMA_Cmd(ATCMD_USART_DMA_TX_Channel, ENABLE); //AT32_CMD_USART_DMA_TX_Channel

	while(!DMA_GetFlagStatus(AT32_CMD_USART_DMA_TX_TC_FLAG));

	DMA_ClearFlag(AT32_CMD_USART_DMA_TX_GL_FLAG);
	DMA_Cmd(ATCMD_USART_DMA_TX_Channel, DISABLE); //,AT32_CMD_USART_DMA_TX_Channel
	USART_DMACmd(AT32_CMD_USART, USART_DMAReq_Tx, DISABLE);//Enable DMA RX //,LEGACY_CMD_USART
	/* DMA 完成代表資料已交給 UART，不一定代表最後一位元已從 UART 送出。
	 * 若要在返回後立即關閉 UART 或切換鮑率，還需等待 UART 的 TC 旗標。
	 * 在下面加入 UART TC 等待。
	 */
	while (USART_GetFlagStatus(AT32_CMD_USART, USART_FLAG_TC) == RESET);
	//u_txlen = 0;
}

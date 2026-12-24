#ifndef ATCMD_AT_PORT_H
#define ATCMD_AT_PORT_H

//#include <stdint.h>
//#include "mh22xx.h"
//#include "mh22xx_flash.h"

#ifdef __cplusplus
extern "C" {
#endif

//#ifndef emacETHADDR0
//#define emacETHADDR0 0x00
//#define emacETHADDR1 0x60
//#define emacETHADDR2 0x6E
//#define emacETHADDR3 0xB4
//#define emacETHADDR4 0x7E
//#define emacETHADDR5 0x34
//#endif

//#define ATCMD_NV_BASE ((uint32_t)0x08020000u - (1024u * 2u))

//#define FLASH_PRC_DONE FLASH_COMPLETE
//#define FLASH_FLAG_PRGMFLR FLASH_FLAG_PGERR
//#define FLASH_FLAG_PRCDN FLASH_FLAG_EOP

///* ---- ATCMD UART TX DMA（etherbridge.c 的 uart_tx() 走 DMA 傳送）----
// * MH2203 的 AT command UART 是 USART2，USART2_TX 固定映射 DMA1 Channel7
// * （F1 型 DMA request 表，與 DM9051 SPI1 用的 Ch2/Ch4~5 不衝突）。
// * 兩個 feature flag 開啟後，uart_tx() 以雙 buffer（uartTXbuf1/2）交替 memcpy，
// * 每次傳送重設 CMAR/CNDTR 後啟動 DMA、輪詢 TC flag 收尾。
// * 只影響本 port（mh2203）；其餘 MCU 工程不含此 header，維持原輪詢路徑。 */
//#ifndef ATCMD_USART_TX_DMA
//#define ATCMD_USART_TX_DMA          /* uart_tx() 改走 USART2 TX DMA */
//#endif
//#ifndef ATCMD_UART_TX_DOUB_BUF
//#define ATCMD_UART_TX_DOUB_BUF      /* TX 雙 buffer（需搭配 ATCMD_USART_TX_DMA 才生效）*/
//#endif

//#if defined(ATCMD_USART_TX_DMA)
//#include "mh22xx_dma.h"
///* etherbridge.c 歷史遺留的兩套 channel 命名（AT32 舊工程沿用），指到同一條 DMA */
//#define LEGACY_CMD_USART                USART2
//#define ATCMD_USART_DMA_TX_Channel      DMA1_Channel7
//#define AT32_CMD_USART_DMA_TX_Channel   DMA1_Channel7
//#define AT32_CMD_USART_DMA_TX_TC_FLAG   DMA1_FLAG_TC7
//#define AT32_CMD_USART_DMA_TX_GL_FLAG   DMA1_FLAG_GL7

//void atcmd_uart_dma_tx_init(void);
//#endif

//void atp_uart_init(uint32_t baud, uint8_t wordlen, uint8_t parity, uint8_t stop);
///* 開機用：純讀 DataFlash 並據以設定 UART。不 printf、不寫 flash。
// * 須在 project_board_bringup() 之後、project_board_banner() 之前呼叫。 */
//void atp_boot_uart_init(void);
//void atp_uart_putc(char c);
//char *atp_uart_rx_buf(void);
//unsigned int atp_uart_rx_len(void);
//void atp_uart_rx_clear(void);
//int atp_uart_rx_ready(void);

//void atp_nv_erase(void);
//void atp_nv_write_word(uint32_t idx, uint32_t word);
//uint32_t atp_nv_read_word(uint32_t idx);
//void atp_nv_commit(void);

//void atp_system_reset(void);
//uint32_t atp_mstick(void);

//void atcmd_platform_init(void);
//void atcmd_platform_poll(void);

//void ATCMD_USART_IRQHandler(void);
//void USART2_IRQHandler(void);

//FLASH_Status atp_flash_erase_page(uint32_t addr);
//FLASH_Status atp_flash_program_word(uint32_t addr, uint32_t data);

//#define FLASH_Unlock()          ((void)0)
//#define FLASH_Lock()            atp_nv_commit()
//#define FLASH_ClearFlag(flags)  ((void)(flags))
//#define FLASH_ErasePage(addr)   atp_flash_erase_page((addr))
//#define FLASH_ProgramWord(a, d) atp_flash_program_word((a), (d))

#define boolean		confirm_state  //MCU orient

#ifdef __cplusplus
}
#endif

#endif /* ATCMD_AT_PORT_H */

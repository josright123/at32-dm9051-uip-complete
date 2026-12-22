/*
* board_config.h — AT32F413 + DM9051 板級設定
*
* 接腳已依 Chang 提供的實際接線填好：SPI1 SCK=PA5、MISO=PA6、
* MOSI=PA7、CS=PA4、RST=PB8、INT=PC7。
* INT 目前不用（輪詢收封包），先設為輸入預留。
*/
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stdint.h>
#include "at32f413.h"

#define PROJECT_MCU_NAME  "AT32F413"

/* ---- 網路設定（可直接改） ---- */
#define BOARD_IP_ADDR {192, 168, 6, 100}
#define BOARD_NETMASK {255, 255, 255, 0}
#define BOARD_GATEWAY {192, 168, 6, 1}
/* 本地管理 MAC（第一個 byte 的 bit1 = 1），同一網路不要重複 */
#define BOARD_MAC_ADDR {0x02, 0x00, 0x00, 0x00, 0x00, 0x01}

/* ---- DM9051 接腳（Chang 提供） ---- */
//#define BOARD_SPI SPI1
//#define BOARD_SPI_CRM_CLOCK CRM_SPI1_PERIPH_CLOCK
//#define BOARD_SCK_PORT GPIOA
//#define BOARD_SCK_PIN GPIO_PINS_5
//#define BOARD_MISO_PORT GPIOA
//#define BOARD_MISO_PIN GPIO_PINS_6
//#define BOARD_MOSI_PORT GPIOA
//#define BOARD_MOSI_PIN GPIO_PINS_7
//#define BOARD_CS_PORT GPIOA
//#define BOARD_CS_PIN GPIO_PINS_4
//#define BOARD_RST_PORT GPIOB
//#define BOARD_RST_PIN GPIO_PINS_8
//#define BOARD_INT_PORT          GPIOC
//#define BOARD_INT_PIN           GPIO_PINS_7
#define BOARD_USART1_TX_PORT    GPIOA
#define BOARD_USART1_TX_PIN     GPIO_PINS_9
#define BOARD_USART1_RX_PORT    GPIOA
#define BOARD_USART1_RX_PIN     GPIO_PINS_10
///* SPI 時鐘分頻：預設系統時鐘 HICK 8 MHz、APB2 不分頻，
//DIV_2 → SPI 4 MHz，先求穩定；之後拉高系統時鐘時注意 SPI 先 ≤10 MHz */
//#define BOARD_SPI_MCLK_DIV SPI_MCLK_DIV_2

/* ---- 板級函式（board_config.c 實作） ---- */

/* SysTick 1 ms 中斷啟動（uIP 計時與 board_delay_ms 都靠它），main 一開始呼叫 */
void board_systick_init(void);

///* 初始化 SPI 主模式 + CS/RST GPIO（CS、RST 預設拉高） */
//void board_spi_init(void);

///* 送出一個 byte 並回傳同時收到的 byte（全雙工） */
//uint8_t board_spi_transfer(uint8_t tx);

///* CS 控制：1 = 拉高（結束傳輸），0 = 拉低（開始傳輸） */
//void board_dm9051_cs(int high);

///* RST 控制：1 = 拉高，0 = 拉低（reset） */
//void board_dm9051_rst(int high);

///* DM9051 INT 是否觸發（低電位有效）；輪詢模式可不用，驗證時可 Watch */
//int board_dm9051_int_asserted(void);

///* USART1 除錯輸出（TX=PA9、RX=PA10，8N1） */
void board_usart1_init(uint32_t baudrate);
void board_usart1_puts(const char *str);

/* 毫秒延遲 */
void board_delay_ms(uint32_t ms);

#endif /* BOARD_CONFIG_H */

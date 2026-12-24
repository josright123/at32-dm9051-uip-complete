/**
  **************************************************************************
  * @file     at32f413_board.h
  * @brief    header file for at32f413 board support.
  **************************************************************************
  */

#ifndef __AT32F413_BOARD_H
#define __AT32F413_BOARD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stdio.h"
#include "at32f413.h"

/** @addtogroup AT32F413_board
  * @{
  */

///* PRINT_UART / PIN_UART selection ----------------------------------------- */
//#ifndef PRINT_UART_TX_GPIO_CRM_CLK
//#define PRINT_UART_TX_GPIO_CRM_CLK   CRM_GPIOA_PERIPH_CLOCK
//#endif
//#ifndef PRINT_UART_TX_PORT
//#define PRINT_UART_TX_PORT           GPIOA
//#endif
//#ifndef PRINT_UART_TX_PIN
//#define PRINT_UART_TX_PIN            GPIO_PINS_9
//#endif
//#ifndef PRINT_UART_RX_GPIO_CRM_CLK
//#define PRINT_UART_RX_GPIO_CRM_CLK   CRM_GPIOA_PERIPH_CLOCK
//#endif
//#ifndef PRINT_UART_RX_PORT
//#define PRINT_UART_RX_PORT           GPIOA
//#endif
//#ifndef PRINT_UART_RX_PIN
//#define PRINT_UART_RX_PIN            GPIO_PINS_10
//#endif
//#ifndef PRINT_UART_CRM_CLK
//#define PRINT_UART_CRM_CLK           CRM_USART1_PERIPH_CLOCK
//#endif
//#ifndef PRINT_UART
//#define PRINT_UART                   USART1
//#endif
//#ifndef PRINT_UART_IRQn
//#define PRINT_UART_IRQn              USART1_IRQn
//#endif

///* PINS_UART (second UART for bridge) -------------------------------------- */
//#ifndef PINS_UART_TX_GPIO_CRM_CLK
//#define PINS_UART_TX_GPIO_CRM_CLK    CRM_GPIOA_PERIPH_CLOCK
//#endif
//#ifndef PINS_UART_TX_PORT
//#define PINS_UART_TX_PORT            GPIOA
//#endif
//#ifndef PINS_UART_TX_PIN
//#define PINS_UART_TX_PIN             GPIO_PINS_2
//#endif
//#ifndef PINS_UART_RX_GPIO_CRM_CLK
//#define PINS_UART_RX_GPIO_CRM_CLK    CRM_GPIOA_PERIPH_CLOCK
//#endif
//#ifndef PINS_UART_RX_PORT
//#define PINS_UART_RX_PORT            GPIOA
//#endif
//#ifndef PINS_UART_RX_PIN
//#define PINS_UART_RX_PIN             GPIO_PINS_3
//#endif
//#ifndef PINS_UART_CRM_CLK
//#define PINS_UART_CRM_CLK            CRM_USART2_PERIPH_CLOCK
//#endif
//#ifndef PINS_UART
//#define PINS_UART                    USART2
//#endif
//#ifndef PINS_UART_IRQn
//#define PINS_UART_IRQn               USART2_IRQn
//#endif

/**************** define print uart ******************/
#define PINS_UART                       USART1
#define PINS_UART_CRM_CLK               CRM_USART1_PERIPH_CLOCK
#define PINS_UART_TX_GPIO_CRM_CLK       CRM_GPIOA_PERIPH_CLOCK

#define PINS_UART_TX_PIN                GPIO_PINS_9
#define PINS_UART_TX_GPIO               GPIOA
#define PINS_UART_RX_PIN                GPIO_PINS_10   /* RX: PA10 */
#define PINS_UART_RX_GPIO               GPIOA
#define PINS_UART_IRQn                  USART1_IRQn

/**************** define PIN uart ******************/
#define TEST_UART_UART                   USART2
#define PRINT_UART_CRM_CLK               CRM_USART2_PERIPH_CLOCK //(new)
#define PRINT_UART_TX_GPIO_CRM_CLK       CRM_GPIOA_PERIPH_CLOCK //(already)

#define PRINT_UART_TX_PIN                GPIO_PINS_2
#define PRINT_UART_TX_GPIO               GPIOA
#define PRINT_UART_RX_PIN                GPIO_PINS_3
#define PRINT_UART_RX_GPIO               GPIOA
#define PRINT_UART_IRQn                   USART2_IRQn

/* Function prototypes ----------------------------------------------------- */
void CLK_Configuration(void);
void CLK_Configuration_f413(void);
//void usart_debug_udp_print_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);
void usart_pins_init(uint32_t baudrate, uint8_t wordlen,
	uint8_t parity, uint8_t stop);
void usart_send_string(usart_type *usart_x, const char *str);
void usart_send_data(usart_type *usart_x, uint8_t *buf, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* __AT32F413_BOARD_H */

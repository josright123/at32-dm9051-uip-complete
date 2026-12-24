
//typedef enum {FALSE = 0, TRUE = !FALSE} confirm_state;
//of 
//#include "at32f413_board.h" //"at32f403a_407_board.h" //#include "mh2203_board.h"

#define ALWAYS_RANDOM		1
#define RANDOM_DEBUG		0
#define UIP_CLOSE_DEBUG		0 // to close connection
#define HAPPEN_DEBUG		1
#define HAPPEN_PEEK_ARP		0 // arp related log
#define UDP_PRINT_LOG		1 // 1 // 0
#define APPSTATE_LOG		0 // app state flag
#define CLOSE_STATE_STUDY	0
#define ATCMD_DBG_LOG		0
#define ROLE0_TCP_LOG	0
#define ROLE1_TCP_LOG	0
#define ROLE2_TCP_LOG	0
#define ROLE3_UDP_LOG	0
#define ROLE4_UDP_LOG	0
#define ROLE5_UDP_LOG	0
#define UDP_ENGINEER_LOG	1

#define UPDATE_UDP_CONN_TBL_DBG 1
#define KEEPALIVE_RX_DBG_EN 0
#define U2ETH_TEMP_DATA_MODE_LOG	0 //1

/* Build identity compatibility aliases (low-risk, no source selection change). */
#ifndef BUILD_TARGET_NAME
#define BUILD_TARGET_NAME SDK_BUILD_TARGET_NAME
#endif

#if (SDK_BUILD_BOARD_F413 == SDK_BOARD_F414)
#ifndef BOARD_F413
#define BOARD_F413 1
#endif
#endif

#if (SDK_BUILD_NET_STACK_UIP == SDK_NET_STACK_UIP)
#ifndef NET_STACK_UIP
#define NET_STACK_UIP 1
#endif
#ifndef USE_UIP
#define USE_UIP 1
#endif
#endif

#if (SDK_BUILD_DM9051_PORT == SDK_DM9051_PORT_SPI1_DMA)
#ifndef DM9051_PORT_SPI1_DMA
#define DM9051_PORT_SPI1_DMA 1
#endif
#endif

//#define UDP_LOG_EN 1

#define PER_BOOT_BANNER		"AT32F403a u2Eth_BOOT"
#define U2ETH_BOOT_BANNER	"MCU u2Eth_BOOT!" //unused
#define BOOT_BANNER	"mh2203 u2Eth"
#define U2ETH_BANNER	"mh2203 u2Eth!" //unused
//#define APP_BANNER	"mh2203 u2Eth" //NOT USED!


#define UDP_HEAD "[UX] "

/* Deferred reset minimum delay window (ms). Tune per board: 10/20/30. */
#define ATCMD_RESET_DELAY_MS 20U

/* 純 "+++"（不帶 CR/LF）的 AT escape：標準做法以 guard time 靜默區隔。
 * 收到剛好 3 個 '+' 且其後靜默達 guard 才視為 escape，避免把 "+++data"
 * 這類一般透傳資料誤判。單位為 atp_mstick() 的 ms tick。
 * 100ms = fold between AT command interactivity（low latency）vs. reliability（zero false-positive）。*/
#ifndef TRANS_ESCAPE_GUARD_MS
#define TRANS_ESCAPE_GUARD_MS 100u
#endif
#ifndef ATCMD_ESCAPE_GUARD_MS
#define ATCMD_ESCAPE_GUARD_MS 5050u //1050u //1500u //100u
#endif

#ifndef ATCMD_ESCAPE_GUARDv_MS
#define ATCMD_ESCAPE_GUARDv_MS 1000u //500u
#endif


//extern const char *udp_udpconn_name[];

typedef enum {
    ADOPTE_CONST_MODE  = 0,
    ADOPTE_EEPROM_MODE,
    ADOPTE_FLASH_MODE
} adopt_mode;

//typedef struct dm9051_regist_mac_t {
//    adopt_mode adopt_mode;
//    int (* mac_f)(void);
//    struct uip_eth_addr macaddr;
//} dm9051_regist_mac;

//typedef struct dm9051_mac_conf_t {
//    dm9051_regist_mac cfg;
//} dm9051_mac_conf;

/* =========================================================================
 * IP Configurations (Merged from eth.h) : "ip_status.h"
 * ========================================================================= */
#define ADDR_LENGTH                     (4)





/* =========================================================================
 * BSP Abstraction Layer (Macros)
 * ========================================================================= */
#define BSP_CLOCK_INIT()          CLK_Configuration()
#define BSP_UART_INIT(baud,wl,par,bt)       uart_print_init(baud,wl,par,bt) //.uart_print_init
#define BSP_SYSTEM_TIMER_INIT()   do { hw_systick_10ms_init(); hw_tmr_10ms_init(); } while(0)




/* =========================================================================
 * Application Init Functions (Merged from eth.h)
 * ========================================================================= */
void CLK_Configuration(void);
void uart_print_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop);
//void UART_Configuration(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop); //1
void UART_CMD_Init_Update(uint32_t baud, uint16_t wordlen, uint16_t parity, uint16_t stop); //2


void handle_u2eth_usart2_u8(uint8_t c);
void handle_u2eth_usart2_idle(void);
//void u2eth_rx_pop_u32comBytes_poll(void);


/* ========================================================================== */
/* Boot and Timer Configurations (merged from boot_status.h)                  */
/* ========================================================================== */

//#ifndef __BOOT_STATUS_H
//#define __BOOT_STATUS_H
/* System Timer Source Options */
#define PRIMARY_TIMER_SRC_TMR5            	0  /* 0: TMR5 */
#define PRIMARY_TIMER_SRC_SYSTICK         	1  /* 1: SYSTICK */
/* Timer identity */
typedef enum {
    TIMER_SRC_TMR5    = PRIMARY_TIMER_SRC_TMR5,
    TIMER_SRC_SYSTICK = PRIMARY_TIMER_SRC_SYSTICK
} sys_timer_id_t;
//#endif /* __BOOT_STATUS_H */

#define CFG_PRIMARY_TIMER_SRC   			PRIMARY_TIMER_SRC_SYSTICK  /* 0: TMR5, 1: SYSTICK */

void hw_delay_init(void);
void hw_delay_ms(uint16_t nms);


void time_update(sys_timer_id_t caller_id);
//uint32_t atp_mstick(void);


/* usart_control_core.c
 */
void u2eth_rx_pop_pending(void);


uint16_t init_random_number(void);
uint16_t last_random_number(void);
void rotate_random_and_show(const char *head);


#define BSP_NET_GET_LINK_STATUS() net_link_update()
uint16_t net_link_update(void);



/* "udp_log.h"
 */
uint8_t on_udp_print(char uartchar);
uint8_t on_udp_buf_print(const uint8_t *src, uint16_t len);

#define _printf printf
#define null_print null_printf
#define udp_print printf
#define udp_printf printf

//#define atm_print atcmd_printf
//#define atm_printf atcmd_printf
//#define atcmd_print atcmd_printf
//void atcmd_printf(const char *format, ...);

#define atm_print hal_print
#define atm_printf hal_print
#define atcmd_print hal_print
//void hal_print(const char *format, ...);
//#include "dm9051_port.h" //[TEMP]
//#define hal_print hal_drv_print //[TEMP]

void null_printf(const char *format, ...);

//void dm9051_set_link_flags(int now_link_stat, uint8_t nsr);

void hook_u_writeuart2(uint8_t c);


/* Only for "at32f403a_407_local.h"
 */
void hal_systick_handler(void);

/* "hal f413 system.h"
 */
void hal_atcmd_rst(void);

/* "uart_constants.h"
 */
void hal_uart_at_trans_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);
void hal_uart_debug_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop); //2'
const char *hal_uart_at_trans_get_name(void);
void hal_uart_at_trans_write(const uint8_t *src, uint16_t len);
void hal_uart_at_trans_write_byte(uint8_t byte);
#if 1
void hal_uart_debug_write_byte(uint8_t byte);
#endif
int16_t hal_uart_at_trans_try_read_byte(void);
int16_t hal_uart_debug_try_read_byte(void);

#ifndef __DEVELOP_CONF_H__
#define __DEVELOP_CONF_H__
#include <stdint.h>

#include "sdk_build_config.h"
#include "sdk_types.h"
#include "eth.h"
#include "uip.h"
#include "main_control.h"

#include "at32f413_board.h" //"at32f403a_407_board.h" //#include "mh2203_board.h"
#include "developer_common_local.h" // To do split
boolean u2eth_comBytes_guard_ms_to_trans(void);

#if 0
//#define ALWAYS_RANDOM		1
//#define RANDOM_DEBUG		0
//#define UIP_CLOSE_DEBUG		0 // to close connection
//#define HAPPEN_DEBUG		1
//#define HAPPEN_PEEK_ARP		0 // arp related log
//#define UDP_PRINT_LOG		1 // 1 // 0
//#define APPSTATE_LOG		0 // app state flag
//#define CLOSE_STATE_STUDY	0
//#define ATCMD_DBG_LOG		0
//#define ROLE0_TCP_LOG	0
//#define ROLE1_TCP_LOG	0
//#define ROLE2_TCP_LOG	0
//#define ROLE3_UDP_LOG	0
//#define ROLE4_UDP_LOG	0
//#define ROLE5_UDP_LOG	0
//#define UDP_ENGINEER_LOG	1

//#define UPDATE_UDP_CONN_TBL_DBG 1
//#define KEEPALIVE_RX_DBG_EN 0
//#define U2ETH_TEMP_DATA_MODE_LOG	0 //1

///* Build identity compatibility aliases (low-risk, no source selection change). */
//#ifndef BUILD_TARGET_NAME
//#define BUILD_TARGET_NAME SDK_BUILD_TARGET_NAME
//#endif

//#if (SDK_BUILD_BOARD_F413 == SDK_BOARD_F414)
//#ifndef BOARD_F413
//#define BOARD_F413 1
//#endif
//#endif

//#if (SDK_BUILD_NET_STACK_UIP == SDK_NET_STACK_UIP)
//#ifndef NET_STACK_UIP
//#define NET_STACK_UIP 1
//#endif
//#ifndef USE_UIP
//#define USE_UIP 1
//#endif
//#endif

//#if (SDK_BUILD_DM9051_PORT == SDK_DM9051_PORT_SPI1_DMA)
//#ifndef DM9051_PORT_SPI1_DMA
//#define DM9051_PORT_SPI1_DMA 1
//#endif
//#endif

//#define PER_BOOT_BANNER		"AT32F403a u2Eth_BOOT"
//#define U2ETH_BOOT_BANNER	"MCU u2Eth_BOOT!" //unused
//#define BOOT_BANNER	"mh2203 u2Eth"
//#define U2ETH_BANNER	"mh2203 u2Eth!" //unused
////#define APP_BANNER	"mh2203 u2Eth" //NOT USED!

////extern const char *udp_udpconn_name[];

//typedef enum {
//    ADOPTE_CONST_MODE  = 0,
//    ADOPTE_EEPROM_MODE,
//    ADOPTE_FLASH_MODE
//} adopt_mode;

//typedef struct dm9051_regist_mac_t {
//    adopt_mode adopt_mode;
//    int (* mac_f)(void);
//    struct uip_eth_addr macaddr;
//} dm9051_regist_mac;

//typedef struct dm9051_mac_conf_t {
//    dm9051_regist_mac cfg;
//} dm9051_mac_conf;

///* =========================================================================
// * IP Configurations (Merged from eth.h) : "ip_status.h"
// * ========================================================================= */
//#define ADDR_LENGTH                     (4)



/* Define the DAVICOM network interface name. */
#define DM_IFNAME0 'd'
#define DM_IFNAME1 'm'

///* =========================================================================
// * Application Init Functions (Merged from eth.h)
// * ========================================================================= */
//void CLK_Configuration(void);
//void uart_print_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop);
////void UART_Configuration(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop); //1
//void UART_CMD_Init_Update(uint32_t baud, uint16_t wordlen, uint16_t parity, uint16_t stop); //2

//void usart_debug_udp_print_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop); //2'
//void uart_pins_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop); //2'
//void usart_at_command_trans_init(uint32_t baud, uint8_t wordlen, uint8_t parity, uint8_t stop);
//const char *usart_at_command_trans_name(void);

/* =========================================================================
 * uIP device & protocol functions
 * ========================================================================= */
/*
 * Canonical MH2203 uIP runtime is owned by SSDK/stacks/uip/.
 * This target-level config header remains only as the project-local glue layer.
 */

/* netconf_uip.c ownership: config/link glue */
//void _netdev_low_level_init(void);
//void netif_set_at_type_addr_u(void);

/* net_port_uip_runtime.c ownership: runtime I/O + periodic loops */
//void tapdev_init(void);
//uint16_t _netdev_process_rx(void);
//void     netdev_process_timers(void);
//void netdev_flush_tx_app(void);
//u16_t ethernetif_input(void);
//err_t ethernetif_output(void);

/* main_control.c ownership: scheduler helper calling runtime RX */
//void _netdev_process_input(void);

/* net_state_machine.c ownership: link polling state transitions */
int link_down_poll(void);  // in __NET_PORT_UIP_BOUNDARY_H__

//void display_loop_ops(void);
//void     uip_input_protocol(void);

void system_timer_init(void);
//void time_update(sys_timer_id_t caller_id);
//uint32_t atp_mstick(void);

/* ========================================================================== */
/* Delay functions                                                            */
/* ========================================================================== */
//void delay_us(uint32_t numberUs);
//void delay_ms(uint16_t numberMs);
int tapdev_link_loop_once_succeed(void);


///* =========================================================================
// * BSP Abstraction Layer (Macros)
// * ========================================================================= */
//#define BSP_CLOCK_INIT()          CLK_Configuration()
//#define BSP_DELAY_INIT()          hw_delay_init() //Delay_Init()
//#define BSP_DELAY_MS(ms)          hw_delay_ms(ms) //Delay_Ms(ms)
//#define BSP_UART_INIT(baud,wl,par,bt)       uart_print_init(baud,wl,par,bt) //.uart_print_init
//#define BSP_SYSTEM_TIMER_INIT()   do { hw_systick_10ms_init(); hw_tmr_10ms_init(); } while(0)
const char* hal_active_interrupt_desc(void);
#define BSP_IRQ_DESC()            hal_active_interrupt_desc()

//uint16_t net_link_update(void);
//#define BSP_NET_GET_LINK_STATUS() net_link_update()

//#define UDP_LOG_EN 1

//#define UDP_HEAD "[UX] "

//#include "at32f413_board.h" //"at32f403a_407_board.h" //#include "mh2203_board.h"
//#define _printf printf
//#define null_print null_printf
//#define udp_print printf
//#define udp_printf printf
//#define atm_print atcmd_printf
//#define atm_printf atcmd_printf
////#define atcmd_print atcmd_printf

//void null_printf(const char *format, ...);
//void atcmd_printf(const char *format, ...);
//void u2eth_rx_pop_pending(void);

///* Deferred reset minimum delay window (ms). Tune per board: 10/20/30. */
//#define ATCMD_RESET_DELAY_MS 20U

///* 純 "+++"（不帶 CR/LF）的 AT escape：標準做法以 guard time 靜默區隔。
// * 收到剛好 3 個 '+' 且其後靜默達 guard 才視為 escape，避免把 "+++data"
// * 這類一般透傳資料誤判。單位為 atp_mstick() 的 ms tick。
// * 100ms = fold between AT command interactivity（low latency）vs. reliability（zero false-positive）。*/
//#ifndef TRANS_ESCAPE_GUARD_MS
//#define TRANS_ESCAPE_GUARD_MS 100u
//#endif
//#ifndef ATCMD_ESCAPE_GUARD_MS
//#define ATCMD_ESCAPE_GUARD_MS 5050u //1050u //1500u //100u
//#endif

//#ifndef ATCMD_ESCAPE_GUARDv_MS
//#define ATCMD_ESCAPE_GUARDv_MS 1000u //500u
//#endif

//#ifndef ATCMD_ESCAPE_GUARD5_MS
//#define ATCMD_ESCAPE_GUARD5_MS 1000u //700u //500u
//#endif

//void EthernetInit_Done_ready_prompt(char *head);

//void handle_u2eth_usart2_u8(uint8_t c);
//void handle_u2eth_usart2_idle(void);
////void u2eth_rx_pop_u32comBytes_poll(void);
//boolean u2eth_comBytes_guard_ms_to_trans(void);

//int SER_PutChar(int ch);
//void hook_u_writeuart2(uint8_t c);

const char *uip_flag_desc(void);

//uint16_t init_random_number(void);
//uint16_t last_random_number(void);
//void rotate_random_and_show(const char *head);

//void dm9051_set_link_flags(int now_link_stat, uint8_t nsr);

///* "udp_log.h"
// */
//uint8_t on_udp_print(char uartchar);

/* "at32f403a_407_local.h"
 */
void hal_systick_handler(void);
//void hal_uart_at_trans_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);
//void hal_uart_debug_init(uint32_t baudrate, uint16_t wordlen, uint16_t parity, uint16_t stop); //2'
//const char *hal_uart_at_trans_get_name(void);
//void hal_uart_at_trans_write(const uint8_t *src, uint16_t len);
//void hal_uart_at_trans_write_byte(uint8_t byte);
//#if 1
//void hal_uart_debug_write_byte(uint8_t byte);
//#endif
//int16_t hal_uart_at_trans_try_read_byte(void);
//int16_t hal_uart_debug_try_read_byte(void);
//void hal_atcmd_rst(void);

//void hw_delay_init(void);
//void hw_delay_ms(uint16_t nms);
#endif

#endif











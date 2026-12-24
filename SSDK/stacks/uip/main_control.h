#ifndef __MAIN_CONTROL_H__
#define __MAIN_CONTROL_H__

/*
 * Canonical MH2203 uIP runtime implementation lives under SSDK/stacks/uip/.
 * The legacy duplicate under SSDK/projects/keil/mh2203_uip/program/__main_control.c
 * was retired to avoid drift between generated runtime code and the active Keil target.
 */

#include <stdint.h>
#include "uip.h"
#include "sdk_types.h"

#define Hard_init_start	1
#define Soft_init_start	1

#include "at_port.h" // for 'bollean'
//uint32_t atp_mstick(void);
/**
  * @brief confirm state
  */
//typedef enum {FALSE = 0, TRUE = !FALSE} confirm_state; //in f403a, is #include "at32f403a_407.h"

//#define boolean		confirm_state  //MCU orient

/** 
 * @brief 每次主迴圈最多處理的網路封包數量
 *        避免在網路風暴時佔用全部 CPU 資源，導致其他即時任務被延遲。
 */
#define MAX_RX_PACKETS_PER_LOOP 8

typedef enum {
    NET_STATE_INIT = 0,          /* boot / entry state */
    NET_STATE_LINK_DOWN,         /* physical link missing; waiting for link-up */
    NET_STATE_LINK_UP,           /* link recovered; starting setup path */
    NET_STATE_WAIT_IP,           /* waiting for DHCP or static IP bind */
    NET_STATE_READY              /* network ready for traffic */
} NetState;

extern NetState g_net_state;
extern uint8_t has_bound_ready_flg;

/* =========================================================================
 * Network Porting Interfaces
 * ========================================================================= */
void netdev_process_input(void);

/* =========================================================================
 * Main Application Control Interfaces
 * ========================================================================= */

typedef struct {
    uip_ipaddr_t ip_addr;
    uint16_t lport;
    uint16_t rport;
} EtherBridge_t;

typedef struct {
    uint8_t role;
    EtherBridge_t conn_param;
} FunctionConfig_t;

void project_clock_init(void);
//void project_delay_init(void);
void project_board_init(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);
//void project_low_level_init(void);
void project_low_level_init1(void);
uint32_t uip_phc_generate_random_number(void);
void project_net_init(void);
void project_net_log(char *head);
void project_partial_steps(void);
void project_scheduler_steps(void);
int init_print_license(void);
void project_print_license(int license);
void dhcpc_preset_ifconfig(const uip_ipaddr_t ip,
			   const uip_ipaddr_t mask,
			   const uip_ipaddr_t gateway);
void dhcp_net_set_mode(uint8_t sw);
void dhcp_init(void);
int dhcpc_wait_bound(void);
void dhcp_net_loop(void); //slience dhcp, only
void project_net_loop(void);
void project_ready_loop(void);
void project_no_license_steps(int lincense);
void project_do_license_steps(int lincense);

void handle_ip_ready(uint8_t show_ipconfig);

#endif /* __MAIN_CONTROL_H__ */

#ifndef __SSDK_ATCOMMAND_H__
#define __SSDK_ATCOMMAND_H__

#include <stdint.h>
#include "uip.h"
#include "clock.h"
#include "timer.h"
#include "board_def.h"

#define IPSPP_VERSION_CORE	"IPSPP1001_V1.0.6R0 Release 2026-07-17" " (Build: " __DATE__ ")"
#define IPSPP_VERSION				"@" " " PROJECT_MCU_NAME " " IPSPP_VERSION_CORE
#define IPSPP_MANUAL_TEST		"$." " " PER_BOOT_BANNER " " "Manual Test, at_type.dhcpc_mode = TRUE;"

#ifdef UIP_USE_BIGDATA_SIZE
#define RecData_Size	2920
#else
#define RecData_Size	1460
#endif

#define TransData_Size	1472

#define ROLE_TCP_SERVER		0
#define ROLE_TCP_DCLIENT	1
#define ROLE_TCP_SCLIENT	2
#define ROLE_UDP_SERVER		3
#define ROLE_UDP_DCLIENT	4
#define ROLE_UDP_SCLIENT	5

#define MAC_ADDRH_MAP(a1,a2,a3,a4,a5,a6)	{a1, a2, a3, a4, a5, a6}
#define IP_ADDR_MAP(p1,p2,p3,p4)					{((p1) | p2 << 8), ((p3) | p4 << 8)}
//#if 0 //original.
//#define DEF_HOSTIP1 				192
//#define DEF_HOSTIP2 				168
//#define DEF_HOSTIP3 				1
//#define DEF_HOSTIP4 				100

//#define DEF_HOSTNS1 				255
//#define DEF_HOSTNS2 				255
//#define DEF_HOSTNS3 				255
//#define DEF_HOSTNS4 				0

//#define DEF_HOSTGW1 				192
//#define DEF_HOSTGW2 				168
//#define DEF_HOSTGW3 				1
//#define DEF_HOSTGW4 				1

//#define DEF_PORTNUM				8080
//#endif

#define NET_MAC_ADDR					MAC_ADDRH_MAP(0x00, 0x60, 0x6e, 0xe6, 0x25, 0x25)
#define ATCMD_MAC_UNSET_BYTES	MAC_ADDRH_MAP(0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u)

#define NET_IP_ADDR_DEF		IP_ADDR_MAP(192,168,1,100) /* tcp_sconn application */
#define DEF_TCP_RADDRMH1	IP_ADDR_MAP(192,168,1,23) // to MH2203
#define DEF_UDP_RADDRMH1	IP_ADDR_MAP(192,168,1,23) // to MH2203
#define NET_MASK_ADDR_DEF	IP_ADDR_MAP(255,255,255,0)
#define NET_GW_ADDR_DEF		IP_ADDR_MAP(192,168,1,1)

/* TCP LOCAL PORT is random as lastport
 * UDP LOCAL PORT is made identical to .udp_rport restored with 'DEF_UDP_REMOTE_PORT'
 */
#define DEF_TCP_REMOTE_PORT	52000
#define DEF_TCP_LISTEN_PORT	0
#define DEF_UDP_REMOTE_PORT	52000
#define DEF_UDP_LISTEN_PORT	52000

#if 0
/* macro */
/* group 0*/
/* group 1*/
//#define NET_IP_ADDR					IP_ADDR_MAP(192,168,6,25) /* tcp_sconn application */
//#define NET_IP_ADDRH				IP_ADDR_MAP(192,168,1,25) /* tcp_sconn application */

//#define NET_GW_ADDR					IP_ADDR_MAP(192,168,6,1)
//#define NET_GW_ADDRH				IP_ADDR_MAP(192,168,1,254)

//#define DEF_ALL_RADDR				IP_ADDR_MAP(192,168,1,100) // For all (TCP/UDP)
//#define DEF_TCP_RADDR				IP_ADDR_MAP(192,168,6,2) // PC office
//#define DEF_TCP_RADDRMH6			IP_ADDR_MAP(192,168,6,23) // to MH2203
//#define DEF_TCP_RADDRPC   			IP_ADDR_MAP(192,168,1,66) // PC NB Aspiire 55

//#define DEF_PORTNUM					8080  //For all (TCP/UDP)
//#define CLIENT_LOCAL_PORT   		53000 //auto generate
//#define SRV_L_PORT	    			52000
#endif

#define DEF_BAUDRATE	115200
#define DEF_WORDLEN		8
#define DEF_PARITY		0
#define DEF_STOP			1

struct udpbc_state {
  uint8_t state;
  struct uip_udp_conn *conn;
  struct timer timer;
  uint16_t ticks;
  uint8_t serverid[4];
};

struct at_funcation
{
	uint8_t dhcpc_mode;
	uint8_t role;
	uip_ipaddr_t hostip;
	uip_ipaddr_t hostmask;
	uip_ipaddr_t hostgw;
	uint16_t t_lport;
	uip_ipaddr_t tcp_raddr;
	uint16_t tcp_rport;
	uint16_t u_lport;
	uip_ipaddr_t udp_raddr;
	uint16_t udp_rport;
	uint8_t dns_mode;
	uip_ipaddr_t dns_saddr;
	char dns_srvname[32];
	char dns_srvpath[32];
	uint16_t dns_srvport;
	uint8_t keepalive_mode;
	uint8_t keepalive_send_period;
	uint8_t keepalive_no_data_period;
	uint8_t keepalive_send_count;
	uint32_t baudrate;
	uint8_t wordlen;
	uint8_t parity;
	uint8_t stop;
	uint16_t trans_len;
	uint16_t rst_count;
	char devicename[16];
	uint8_t dns_srvname_found;
	uip_ipaddr_t srvname_saddr;
};

struct eeprom_funcation{
	uint8_t macaddr[6];
	uint16_t autoload;
	uint16_t vid;
	uint16_t pid;
	uint16_t pincontrol;
	uint16_t wakeupcontrol2;
	uint8_t control3;
#if JOSRANDOM
	uint32_t ee_lastport;
#endif
};

typedef void (*cmd_handler_t)(char *tmpstr);

typedef struct {
    const char *cmd_name;
    cmd_handler_t handler;
} command_entry_t;

#define USR_MODE(va, vb)		(va)
#define ATSHOW_USR_MODE(vc)	USR_MODE(at_show.vc, at_type.vc)
#define ATTYPE_USR_MODE(vc)	USR_MODE(at_type.vc, at_show.vc)

#define AT_SHOW_MACRO	0
#if AT_SHOW_MACRO
extern struct at_funcation at_type;
extern struct eeprom_funcation eeprom_type;
extern struct at_funcation at_show;
extern struct eeprom_funcation eeprom_show;
#else
extern struct at_funcation at_type;
extern struct eeprom_funcation eeprom_type;
#define at_show			at_type
#define eeprom_show	eeprom_type
#endif

#define ATCMD_FLAG_NO_DATA		0x00u
#define ATCMD_FLAG_TRANS_DATA	0x01u
#define ATCMD_FLAG_ATCMD_DATA	0x02u

extern uint8_t atcmd_flag;

extern char g_u8RecData[RecData_Size];
extern volatile unsigned int gt_u32comRbytes;
extern uint8_t tcp_connected;
extern uint8_t udp_connected;
extern uint8_t tcp_connecting;
extern uint8_t tcp_connected_closed;
extern uint8_t udp_connected_old;
extern boolean boot_start;
extern uint8_t manualset_dns_srvip;
extern uint8_t showp_read_flag;
extern uint8_t UDPSrvConnFlag;

#define AT_TMPSTR_LEN	110
extern char at_tmpstr[AT_TMPSTR_LEN];

int dump_data1(const uint8_t *packet_data, uint16_t packet_len);
int dump_data2(uint8_t *packet_data, uint16_t packet_len);

void atcmd_show_ip4_line(const char *key, uip_ipaddr_t ipaddr);

boolean on_trans_mode(void);
void atcmd_baseline(void);
void resp_at_type(void);
//void role3_resp_listen(void);

#define atcmd_resp_cmd resp_print
void resp_print(const char *format, ...); //void atcmd_resp_cmd(const char *uartTXstr);

boolean atcmd_on_resp_note(void);
void at_cmdProcess(void);
uint8_t at_process_command_string(char *cmdBuf); //(char *tmpstr);
uint8_t is_license_avail(uint8_t show);
void print_license(char *desc);
void show_no_license(void);
void show_valid_license(void);
void at_defaultset(void);
//uint16_t _Show_Dump_the_buff_DataFlash(uint32_t *bufDataFlash);
//void get_dumps_dataflash(uint8_t show);

uint8_t Read_AT_Show_DataFlash(uint8_t inc);
//uint8_t _Read_AT_DataFlash(void);
//uint32_t Read_AT_FlashDWord(uint32_t u32WordIndex);
uint8_t eth_rcv_strtok_process(char *buf, char *tmp[]);
void eth_rcv_strtok_report(uint8_t n);
void eth_rcv_atcmd_process(uint8_t n, char *tmp[]);
void atcmd_help(void);
void atcmd_version(void);
void atcmd_restore(void);
void tcp_init(uint8_t show);
void udp_init(uint8_t show);
void tcp_still_init(uint8_t show);
void u2eth_flash_init(void);
void atcmd_request_reset(void);
void atcmd_handle_deferred_reset(void);
void atcmd_savep(void);
void atcmd_resp_connect_timeout(uip_ipaddr_t *ipaddr, uint16_t rport);
void atcmd_resp_srvname(struct at_funcation *at_xxx, uint8_t sp);
uint8_t strcasecmp_dhcpc_ok(char *tmpstr);
uint8_t atoi_to_baud(char *tmpstr);
uint8_t strtol_mac_ok(char *tmpstr);
void atcmd_show_sys_msg(uint8_t p);
void atcmd_set_baud_msg(void);
void atcmd_baud_msg(void);
void atcmd_baud(void);
//void atcmd_resp_translen(uint16_t trans_len);
//void atcmd_resp_rst_count(uint16_t rst_count);
boolean atcmd_tcpip_role(uint8_t role);
char *make_role_msg(void);
void atcmd_role_command(uint8_t role);
void atcmd_resp_tcpip_role(uint8_t full);
void atsmd_resp_command_err(void);
void atcmd_resp_baud_mode(void);
void atcmd_show_role(void);
void atcmd_show_tcp_srv_status(void);
void atcmd_show_role_introduction(void);
void net_ctrl_udp_connect(struct uip_udp_conn *conn);
void net_stat_role(void);
void net_stat_hostip(void);
void atcmd_show(uint8_t state);
void atcmd_tcpip_dhcpc(uint8_t sw);
void atcmd_tcpip_mac(uint8_t state);
void atcmd_resp_ip(void);
void atcmd_resp_mask(void);
void atcmd_resp_gw(void);
void atcmd_tcpip_ip(char *tmpstr);
void atcmd_tcpip_mask(char *tmpstr);
void atcmd_tcpip_gw(char *tmpstr);
void atcmd_tcpip_tcplport(void);
void udp_server_init(void);
void atcmd_tcpip_tcpconn(void);
void atcmd_tcpip_dnstcpconn(void);
void atcmd_tcpip_udpconn(uint8_t on_role);

uint8_t is_udp_count_trans_conn(struct uip_udp_conn *uip_udp_conn);
uint8_t is_udp_trans_conn(struct uip_udp_conn *conn);

void atcmd_tcpip_keepalive(uint8_t sw);
void atcmd_tcpip_keepalive_config(void);
void ka_spinner_show(void);

/* uip_keepalive_uip_close.h */
//void handle_keepalive_close_pending(uint8_t c);
//uint8_t uip_close_pending_poll(void);

boolean on_trans_out_mode(void);
void eth_rcv_atcmd_to_at_show_process(uint8_t n, char *tmp[]);

void atcmd_resp_dhcpc_mode(uint8_t sw);
void atcmd_dnsc_mode(uint8_t sw);
uint8_t atcmd_show_dns_srvname(struct at_funcation *at_xxx);
void atcmd_dns_srvip(void);

/* common */
//int SER_PutChar(int ch);
//void u_writeuart2(char uartchar);

#endif //__SSDK_ATCOMMAND_H__

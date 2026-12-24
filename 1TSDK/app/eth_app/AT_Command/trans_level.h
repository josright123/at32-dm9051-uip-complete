#ifndef __SSDK_TRANS_LEVEL_H__
#define __SSDK_TRANS_LEVEL_H__

#include <stdio.h>
#include "uip.h"

/* Since debug message:
 *  "(echo print want 2261, send 2220)" to
 *  "(echo print want 2261, send 2261)"
 *  So change from 2220 to 2262.
 */
#define SEND_UDP_RESP_COMMAND_SIZE	2266 //2262 //2220 //1060 //2220 //2200 //1000

#define UDP_REPLY_MAX_PAYLOAD	1472 // MTU 1500 - IP 20 - UDP 8, no fragmentation
#define SEND_UDP_PRINT_EXTEND_SIZE	1060 //2200 //1060
#define SEND_MAX_TRANS_LEN	UDP_REPLY_MAX_PAYLOAD //= 1472

#define ARP_COUNT				2
#define AT_TMPSTR_LEN		110
#define AT_ROLESTR_LEN	22
#define UPDATE_TCP
#define UPDATE_UDP
#define UPDATE_UDP_NULL				0x00
#define UPDATE_UDP_CONNECTED	0x01
#define UPDATE_UDP_RDY				0x02
//#define UPDATE_TCP_CONNECTED	0x10
//#define UPDATE_TCP_RDY			0x20
#define UPDATE_UDP_SEND	(UPDATE_UDP_CONNECTED | UPDATE_UDP_RDY)
//#define UPDATE_TCP_NULL			0x00
//#define UPDATE_TCP_SEND			(UPDATE_TCP_CONNECTED | UPDATE_TCP_RDY)

#define MIN(a, b)	((a < b) ? a : b)

extern struct uip_conn *active_tcp_tcpconn;
extern struct uip_udp_conn *active_udp_tcpconn;
//extern const char *TRANSLEVEL_STR[];

#define TL_ROLE_TX_DBG

#define DHCPC_SERVER_PORT	67
#define DHCPC_CLIENT_PORT	68

struct uip_udp_conn *udp_client_dhcpc(void);
struct uip_udp_conn *udp_client_resolv(void);
struct uip_udp_conn *udp_client_type(const EtherBridge_t *p);

struct uip_udp_conn *udp_server_listening(uint16_t u_lport);
struct uip_udp_conn *udp_server_listen_peer(uip_ipaddr_t *peer_ip, u16_t peer_port);
struct uip_udp_conn *udp_server_listen(void);
struct uip_udp_conn *udp_client_discover(void);

uint8_t srvname_char(char c);
void display_role_tx(void);
//void print_atm_setup(const char *head);
void print_resp_boot(void);
//void print_resp_manual_dhcpc_mode(void);
void atcmd_resp_dhcpc(void);
void atcmd_resp_dnsc(void);
void print_resp_dnsc(void);
void atcmd_resp_establish(void);
void atcmd_resp_tcpip_operation(void);
void atcmd_resp_baud_operation(void);
void atcmd_resp_atcmd_ready(void);
//void atcmd_resp_trans_ready(uint8_t id);
void atcmd_resp_wait_client_ready1(void);
void atcmd_resp_trans_ready1(void);
void atcmd_resp_trans_wait(uint8_t id);
void udp_print_trans_ready(void);
void atcmd_ready(void);
void atcmd_resp_rst(void);
void atcmd_resp_note(void);
void atcmd_tcpip_role_err(uint8_t id, uint8_t role);
#define atcmd_tcpip_role_err7(role)	atcmd_tcpip_role_err(7, role)
#define atcmd_tcpip_role_err8(role)	atcmd_tcpip_role_err(8, role)
void atcmd_should_in_role(uint8_t id, uint8_t role);
void atcmd_now_is_role(void);
const char *role_config_string(uint8_t role);
const char *role_desc_string(uint8_t role);
const char *rolemode_string(uint8_t b);
void atcmd_resp_role_start(uint8_t role);
void atcmd_resp_role_stop(uint8_t role);
void atcmd_resp_role_mode_close(uint8_t role);
void atcmd_resp_listen(char *head, uint16_t rport);
//void atcmd_comp_listen_port(char *head, uint16_t lport);
void atcmd_role_status_and_conn_count(char *head, uint8_t show);
void atcmd_comp_partner_port(char *head, uip_ipaddr_t ipaddr, uint16_t rport);
void atcmd_resp_remote(char *head, struct uip_conn *conn, uint8_t role, uip_ipaddr_t ip_raddr, uint16_t rport, uint16_t lport);
//void atcmd_comp_udp_print_port(char *head, const uip_ipaddr_t ipaddr, uint16_t rport);
//void atcmd_comp_udp_command_port(char *head, const uip_ipaddr_t ipaddr, uint16_t lport);
void atcmd_resp_pc_parameters(char *head);
void log_remote(char *head, uint8_t role, uip_ipaddr_t ip_raddr, uint16_t rport, uint16_t lport);
void log_configured(char *head, uint8_t role, uint16_t lport);
void log_role_start(uint8_t role);
void arp_need_new(void);
void dns_tag_new(void);
uint8_t arp_need_limit(void);
uint8_t tcp_arp_need(void);
uint8_t udp_arp_need(void);
void tapdev_send(void);
void handle_at_show(char *tmpstr);
void display_udp_conn(char *head);
void delete_udp_conn(uint16_t lport, uint16_t rport);
uint8_t get_udp_conn(void);
uint8_t get_udp_conn_table_count(void);
void tcp_quit_ok_clear(int proc, struct uip_conn *conn);
uint8_t get_tcp_close_pending_conn(void);
uint8_t get_tcp_conn_established(void);
uint8_t get_tcp_conn(void);
uint8_t check_tcp_conn(char *head);
uint8_t get_udp_peers_conn(void);
void display_arp(char *head);
typedef enum { PF_MODE_CHAR = 0, PF_MODE_HEX } pfmode;
void display_str(char *buf, size_t tot_len);
void display_data(pfmode pfm, char *buf, size_t len);
void display_str_state(int sta, char *loc, char *head);
void display_str_end(char *head);
void debug_data(char *head, char *buf);
char *trans_strtok(char *tmpstr, char *pattern);
uint8_t hex_a_f_ok(char c);
uint8_t trans_mac_ok(char *tmpstr);
uint8_t srvname_valid_ok(char *buf);
uint16_t dm_uip_port(char *tmpstr);
void uart_clean_pf(const char *head, char *buf, size_t len);
void uart_data_pf(const char *head, pfmode pfm, char *buf, size_t len);
void atoi_connect_ip(char *tmpstr, uip_ipaddr_t *raddr, uint16_t *rport);
#define UPDATE_USART2_RX_DMA
void print_clear_screen(void);
void command_ok(void);
void command_stamp(void);
void command_head(void);

const char *Name_of_TCP_state(struct uip_conn *conn);

uint32_t Get_Read_AT_u32Addr2_data(uint32_t rdAddr2);

uint8_t is_new_offer_flag(void);
uint8_t get_new_offer_flag(void);

uint8_t is_cr(char c);
uint8_t is_cr_lf(char c);
//char lf(void);

//.
uint8_t *dm9006_capture_reserve(const uint8_t header[4], uint16_t len, uint32_t now);
int dm9006_capture_poll(uint32_t now);

#endif //__SSDK_TRANS_LEVEL_H__

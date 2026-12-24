#ifndef __TRANS_SHOW_H__
#define __TRANS_SHOW_H__

#include "atcommand.h"

int atm_printf_log(const char *fmt, ...);

void atcmd_resp_bc(uint16_t boot_count);
void display_role_explore(uint8_t role);
void atcmd_resp_dhcpc_mode_explore(uint8_t sw);
void atcmd_show_ip4_line_explore(const char *key, uip_ipaddr_t ipaddr);
void atcmd_show_conn_ip_explore(const char *key, uip_ipaddr_t ipaddr);
void atcmd_show_conn_port_explore(const char *key, uint16_t port);
void atcmd_resp_listen_explore(char *head, uint16_t lport);
void atcmd_dnsc_mode_explore(uint8_t sw);
void atcmd_show_dns_block_explore(uip_ipaddr_t ipaddr);
void display_data_dnsname_explore(char *buf, size_t srvname_len);
void display_data_srvpath_explore(char *buf, size_t srvpath_len);
void display_keepalive_mode_explore(uint8_t sw);
void display_keepalive_ndp_explore(uint8_t keepalive_no_data_period);
void display_keepalive_sp_explore(uint8_t keepalive_send_period);
void display_keepalive_sc_explore(uint8_t keepalive_send_count);
void atcmd_resp_baud_mode_explore(uint32_t baudrate, uint8_t wordlen,
	uint8_t parity, uint8_t stop);
void atm_translen_explore(uint16_t trans_len);
void atm_rst_count_explore(uint16_t rst_count);
void atm_boot_count_explore(uint32_t boot_count);
void atm_resp_mac_explore(uint8_t *macaddr);
void atm_autoload_explore(uint16_t data);
void atm_vid_explore(uint16_t data1);
void atm_pid_explore(uint16_t data2);
void atm_pincontrol_explore(uint16_t data1, uint16_t data2);
void atm_control3_explore(uint16_t data);

#endif

/*******************************************
 * atcmd_show.c
 * Created 20261018 Joseph
 *
 *******************************************/
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include <ctype.h>
#include <stdio.h>
#include "developer_conf.h"
#include "atcommand.h"
#include "trans_level.h"
#include "trans_level2.h"
#include "trans_strings.h"
#include "trans_show.h"

/**
 * _resp(): Show parameter values from flash.
 * AT command: TRANSLEN 1
 */
#if 1 //[temp debug]
void atcmd_resp_translen(uint16_t trans_len)
{
	sprintf(at_tmpstr, "Transparent Lenght = %d", trans_len);
	atcmd_resp_cmd(at_tmpstr);
}
void atcmd_resp_rst_count(uint16_t rst_count)
{
	sprintf(at_tmpstr, "Rst Count = %d", rst_count);
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_bc(uint16_t boot_count)
{
	sprintf(at_tmpstr, "Boot Count = %lu", 
		boot_count); //eeprom_show.ee_lastport
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_boot_count(uint16_t boot_count)
{
	atcmd_resp_bc(boot_count);

	sprintf(at_tmpstr, //"           " 
		"(rdFlash %x [CTAddress2]: %X)", StartAddress2, boot_count); //eeprom_show.ee_lastport
	atcmd_resp_cmd(at_tmpstr);
}
#endif

void display_role_explore(uint8_t role)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	display_role(role);
}

void atcmd_resp_dhcpc_mode_explore(uint8_t sw)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atcmd_resp_dhcpc_mode(sw);
}

void atcmd_show_ip4_line_explore(const char *key, uip_ipaddr_t ipaddr)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atcmd_show_ip4_line(key, ipaddr);
}


void atcmd_show_conn_ip_explore(const char *key, uip_ipaddr_t ipaddr)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "%s= %d.%d.%d.%d", key,
		uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
		uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_show_conn_port_explore(const char *key, uint16_t port)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "%s= :%d", key,
		port);
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_listen_explore(char *head, uint16_t lport)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atcmd_resp_listen(head, lport);
}

void atcmd_dnsc_mode_explore(uint8_t sw)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atcmd_dnsc_mode(sw);
}

void atcmd_show_dns_block_explore(uip_ipaddr_t ipaddr)
{	
//	atm_print("\t\t");
//	atm_print("\t\t");
	//atcmd_show_dns_block(state);
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "DNS Server IP= %d.%d.%d.%d",
		uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
		uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
	atcmd_resp_cmd(at_tmpstr);

#if 0
	uint8_t state = 1;
	if (state == 0) {
		//&& at_type.dns_mode && at_type.dns_srvname_found)
		if (!atcmd_show_dns_srvname(&at_show))
			atcmd_resp_srvname(&at_show, 1);
	} else {
		atcmd_resp_srvname(&at_show, 1);
	}
#endif
}

void display_data_dnsname_explore(char *buf, size_t srvname_len)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atm_resp_srvname(buf, srvname_len, " "); //display_data(PF_MODE_CHAR, buf, len);
}

void display_data_srvpath_explore(char *buf, size_t srvpath_len)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atm_dns_srvpath(buf, srvpath_len);
}

//void display_keepalive_explore(uint8_t sw,
//	uint8_t keepalive_no_data_period, 
//	uint8_t keepalive_send_period, 
//	uint8_t keepalive_send_count)
//{
//}
void display_keepalive_mode_explore(uint8_t  sw)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	display_keepalive(sw);
}
void display_keepalive_ndp_explore(uint8_t  keepalive_no_data_period)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	display_keepalive_no_data_period(keepalive_no_data_period);
}
void display_keepalive_sp_explore(uint8_t  keepalive_send_period)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	display_keepalive_send_period(keepalive_send_period);
}
void display_keepalive_sc_explore(uint8_t  keepalive_send_count)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	display_keepalive_send_count(keepalive_send_count);
}

void atcmd_resp_baud_mode_explore(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	display_baud_mode(baudrate, wordlen, parity, stop);
}

void atm_translen_explore(uint16_t trans_len)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atcmd_resp_translen(trans_len);
}

void atm_rst_count_explore(uint16_t rst_count)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atcmd_resp_rst_count(rst_count);
}

void atm_boot_count_explore(uint32_t boot_count)
{
	atcmd_resp_boot_count(boot_count);
}

void atm_resp_mac_explore(uint8_t *macaddr)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	atm_resp_mac(macaddr);
}

void atm_autoload_explore(uint16_t data)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "eeprom autoload = %02X", data);
	atcmd_resp_cmd(at_tmpstr);
}

void atm_vid_explore(uint16_t data1)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "eeprom vid = %02X", data1);
	atcmd_resp_cmd(at_tmpstr);
}

void atm_pid_explore(uint16_t data2)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "eeprom pid = %02X", data2);
	atcmd_resp_cmd(at_tmpstr);
}

void atm_pincontrol_explore(uint16_t data1, uint16_t data2)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "eeprom pincontrol = %02X", data1);
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "eeprom wakeupcontrol2 = %02X", data2);
	atcmd_resp_cmd(at_tmpstr);
}

void atm_control3_explore(uint16_t data)
{
//	atm_print("\t\t");
//	atm_print("\t\t");
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "eeprom control3 = %02X", data);
	atcmd_resp_cmd(at_tmpstr);
}

/* SHOW
 * Command
 */
void atcmd_show(uint8_t state) { //(struct at_showrank *show)
	atcmd_resp_dhcpc_mode(at_show.dhcpc_mode);

	display_keepalive(at_show.keepalive_mode);
	//snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive Mode= %d", at_show.keepalive_mode);
	//atcmd_resp_cmd(at_tmpstr);
	
	atcmd_dnsc_mode(at_show.dns_mode); //"DNS Client Mode= 
	
//			sprintf(at_tmpstr, "Trans Lenght = %d", at_show.trans_len);
//			atcmd_resp_cmd(at_tmpstr);
	atcmd_resp_translen(at_show.trans_len);
	
// Display MAC Address 
	atcmd_tcpip_mac(state);
// Display HOST IP Address		
	atcmd_show_ip4_line("ip", at_show.hostip);
// Display Network mask Address 
	atcmd_show_ip4_line("mask", at_show.hostmask);
//Display Getway Address
	atcmd_show_ip4_line("gw", at_show.hostgw);
	
// Display TCP Listen Port
	atcmd_resp_listen("tcp", at_show.t_lport);
	
// Display UDP Listen Port
	atcmd_resp_listen("udp", at_type.u_lport);
	
// Jerry add Display AT Flash TCP Static Client Remote Address and Port
	atcmd_show_conn_line("TCPSCONN", at_show.tcp_raddr, at_show.tcp_rport);
	
// Jerry add Display AT Flash UDP Static Client Remote Address and Port
	atcmd_show_conn_line("UDPSCONN", at_show.udp_raddr, at_show.udp_rport);
	
//		if (at_show.dns_mode) {
	atcmd_show_dns_block(state);
//		}
	
	/*sprintf(at_tmpstr, "DNS Server Path= %s", at_type.dns_srvpath);
	atcmd_resp_cmd(at_tmpstr);*/
	
	// Display Baudrate Setup value
	//atcmd_baud_msg();
	atcmd_resp_baud_mode();

#if 0
	sprintf(at_tmpstr, "(%s)", role_desc_string(at_show.role)); //_show_role
	atcmd_resp_cmd(at_tmpstr);
#endif		
	/*if(state == 1){
		at_show.autoload =
		at_show.pincontrol=
		at_show.wakeupcontrol2=
		at_show.control3 = 
		at_show.vid= 
		at_show.pid= 
		atcmd_resp_cmd(at_tmpstr);
	}*/
#if 0 //[temp debug]
	_resp(at_type.trans_len);
#endif
}

/*
 * atcmd_show(): 同步一次輸出全部 SHOW 行（開機 banner 專用，需維持與後續 printf 的順序）。
 * 開機時無 UDP peer、輸出走 UART，不受 udp_printf 佇列限制。
 */
//void atcmd_show(uint8_t state)
//{
//	int i;
//	for (i = 0; i < ATCMD_SHOW_LINES; i++) {
//		atcmd_show_emit_line(state, i);
//	}
//}

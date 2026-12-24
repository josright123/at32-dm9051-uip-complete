/*******************************************
 * trans_level.c
 * Created 20240513 Joseph
 *
 *******************************************/
#include "developer_conf.h"
//#include "mh2203_board.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include "uip.h"
#include "uip_arp.h"
#include "uipopt.h"
#include "etherbridge.h"
#include "dataflash.h"
#include "atcommand.h"
#include "trans_level.h"
#include "trans_strings.h"
#include "hal_system.h"

uint8_t madd_ok(char c) {
	if (isdigit(c)) //(c >= '0' && c <= '9')
		return 1;
//	if (c >= 'a' && c <= 'f')
//		return 1;
//	if (c >= 'A' && c <= 'F')
//		return 1;
	if (isalpha(c))
		return 1;
	return 0;
}

uint8_t trans_mac_ok(char *tmpstr) {

atm_print("parse_mac_byte trans_mac_ok.tmpstr[0]= %02x\r\n", *tmpstr);
	if (!madd_ok(*tmpstr++))
		return 0;
atm_print("parse_mac_byte trans_mac_ok.tmpstr[1]= %02x\r\n", *tmpstr);
	if (!madd_ok(*tmpstr++))
		return 0;
atm_print("parse_mac_byte trans_mac_ok.tmpstr[2]= %02x\r\n", *tmpstr);
	if (*tmpstr == 0 || *tmpstr == 0x0d)
		return 1;
	return 0;
//	if (*tmpstr != 0 && *tmpstr != 0x0d)
//		return 0;
//	return 1;
}

uint8_t srvname_char(char c) {
	if (isdigit(c)) //(c >= '0' && c <= '9')
		return 1;
//	if (c >= 'a' && c <= 'z')
//		return 1;
//	if (c >= 'A' && c <= 'Z')
//		return 1;
	if (isalpha(c))
		return 1;
	if (c == '/' || c == '.' || c == '+' ||
		c == ':' || c == '#' || c == '?' || c == '@' || c == '-')
		return 1;
	return 0;
}
							
uint16_t dm_uip_port(char *tmpstr) {
	if(atoi(tmpstr) > 65535) {
		atcmd_resp_cmd("Port over 65536, set to 65535");
		return 65535;
	}
	return atoi(tmpstr);
}

char *trans_strtok(char *tmpstr, char *pattern) {
	/* NULL instead tmpstr,
	   Need check if tmpstr */
	char *newstr = strtok(NULL, pattern);
	if (newstr[0] == 0x0d || newstr[0] == 0x0a || newstr[0] == 0x20)
		return NULL;
	return newstr;
}

void command_ok(void)
{
	atm_print("\r\n");
	atm_print(">");
}

void command_stamp(void)
{
	atm_print("\r\n");
}

void command_head(void)
{
	atm_print(">");
}

void atcmd_should_in_role(uint8_t id, uint8_t role)
{
	atm_print("+Err, %s in Role = %u\r\n", TRANSLEVEL_STR[id], role); // 7
}

void atcmd_now_is_role(void)
{
	atm_print("+Now, Role = %u\r\n", at_type.role);
}

void atcmd_tcpip_role_err(uint8_t id, uint8_t role)
{
	atcmd_should_in_role(id, role);
	atcmd_now_is_role();
	//atm_print("+either %s, or %s cannot savep\r\n", role_desc_string(ROLE_TCP_DCLIENT), role_desc_string(ROLE_UDP_DCLIENT));
	atm_print("Configure to role %u for allow excuting this \"%s\" command\r\n", role, role_config_string(role));
}

// role_config_string and role_desc_string moved to trans_strings.c

void atcmd_resp_role_start(uint8_t role) {
	sprintf(at_tmpstr, "%s Start...", role_config_string(role));
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_role_stop(uint8_t role) {
	sprintf(at_tmpstr, "%s Stop...", role_config_string(role));
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_role_mode_close(uint8_t role) {
	sprintf(at_tmpstr, "%s mode closed...", role_config_string(role));
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_listen(char *head, uint16_t rport)
{
	sprintf(at_tmpstr, "%s %s %d", head, TRANSLEVEL_STR[14], rport);
	atcmd_resp_cmd(at_tmpstr);
}

//void atcmd_comp_listen_port(char *head, uint16_t lport)
//{
	//sprintf(at_tmpstr, "%s %s %d.%d.%d.%d lport: %d", head, TRANSLEVEL_STR[14], //"Host listen=", //14
	//	uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr), 
	//	uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr), lport);
	//	atcmd_resp_cmd(at_tmpstr);
	
	//atm_print(" #%s-%s %d.%d.%d.%d: %d\r\n", head, TRANSLEVEL_STR[14],
	//	uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr), 
	//	uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr), lport);
//}

//static 
//void role3_resp_listen(void)
//{
//		atcmd_comp_listen_port("UDP", at_type.u_lport);
//}

//static 
uint8_t atcmd_role_is_tcp_client(uint8_t role)
{
	if ((role == ROLE_TCP_DCLIENT) || (role == ROLE_TCP_SCLIENT))
		return 1;

	return 0;
}

//static 
uint8_t atcmd_role_is_udp_client(uint8_t role)
{
	if ((role == ROLE_UDP_DCLIENT) || (role == ROLE_UDP_SCLIENT))
		return 1;

	return 0;
}

void atm_listen_or_connect_to_port(char *head, const char *actstr, uip_ipaddr_t ripaddr, uint16_t rport)
{
	atm_print(" #%s-%s %d.%d.%d.%d: %u\r\n", head, actstr,
		uip_ipaddr1(ripaddr), uip_ipaddr2(ripaddr), 
		uip_ipaddr3(ripaddr), uip_ipaddr4(ripaddr),
		rport); //":%d", at_type.t_lport
}

void atcmd_show_tcp_srv_status(void)
{
	if (tcp_connected) {
		atcmd_resp_establish();
	} else {
		atcmd_resp_atcmd_ready();
		atcmd_resp_trans_wait(13);
	}
}

void atcmd_show_role_introduction(void)
{
	uip_ipaddr_t ipaddr;
	uip_gethostaddr(ipaddr);

	if (at_type.role == ROLE_TCP_SERVER) {
		atm_listen_or_connect_to_port("TCP", TRANSLEVEL_STR[14], ipaddr, at_type.t_lport); //"Host listen=", //14
		//atcmd_comp_listen_port("TCP", at_type.t_lport);
	} else if (at_type.role == ROLE_UDP_SERVER) {
		atm_listen_or_connect_to_port("UDP", TRANSLEVEL_STR[14], ipaddr, at_type.u_lport); //"Host listen=", //14
		//atcmd_comp_listen_port("UDP", ipaddr, at_type.u_lport);
	} else if (atcmd_role_is_tcp_client(at_type.role)) {
		atm_listen_or_connect_to_port("TCP", TRANSLEVEL_STR[22], at_type.tcp_raddr, at_type.tcp_rport); //"connect-to", //22
		//atm_print(" #%s %u-%s %d.%d.%d.%d: %u\r\n", "ROLE", at_type.role, "connect-to",
		//	uip_ipaddr1(at_type.tcp_raddr), uip_ipaddr2(at_type.tcp_raddr), 
		//	uip_ipaddr3(at_type.tcp_raddr), uip_ipaddr4(at_type.tcp_raddr),
		//	at_type.tcp_rport); //":%d", at_type.t_lport
	} else if (atcmd_role_is_udp_client(at_type.role)) {
		atm_listen_or_connect_to_port("UDP", TRANSLEVEL_STR[22], at_type.udp_raddr, at_type.udp_rport); //"connect-to", //22
		//atm_print(" #%s %u-%s %d.%d.%d.%d: %u\r\n", "ROLE", at_type.role, "connect-to",
		//	uip_ipaddr1(at_type.udp_raddr), uip_ipaddr2(at_type.udp_raddr), 
		//	uip_ipaddr3(at_type.udp_raddr), uip_ipaddr4(at_type.udp_raddr),
		//	at_type.udp_rport);
	}
//	else { //todo role 3
//		atm_listen_or_connect_to_port("UDP", TRANSLEVEL_STR[14], ipaddr, at_type.u_lport); //"Host listen=", //14
//		//atcmd_comp_listen_port("UDP", ipaddr, at_type.u_lport);
//		
//		//uip_ipaddr_t ipaddr;
//		//uip_gethostaddr(ipaddr);
//		//atm_print(" #%s %u-%s %d.%d.%d.%d: %u\r\n", "ROLE", at_type.role, "role-introduction",
//		//	uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr), 
//		//	uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr),
//		//	at_type.u_lport); //":%d", at_type.t_lport
//	}
}

void atcmd_role_status_and_conn_count(char *head, uint8_t show) {
	if (show) {
		switch (at_type.role) {
			case 0:
			  atm_print(" #%s (debug tcp_connected: %02x) cnn %u\r\n",
				head, tcp_connected, get_tcp_conn());
			  break;
			case 1:
			case 2:
			  atm_print(" #%s (debug tcp_connected: %02x) cnn %u\r\n",
				head, tcp_connected, get_tcp_conn());
			  break;
			case 3:
			  atm_print(" #%s (debug udp_connected: %02x) cnn %u\r\n",
				head, udp_connected, get_udp_conn());
			  break;
			case 4:
			case 5:
			  atm_print(" #%s (debug udp_connected: %02x) cnn %u\r\n",
				head, udp_connected, get_udp_conn());
			  break;
		}
	}
}

//void atcmd_comp_partner_port(char *head, uip_ipaddr_t ipaddr, uint16_t rport)
//{
//	sprintf(at_tmpstr, "%s %s %d.%d.%d.%d: %d", head, TRANSLEVEL_STR[15],
//						uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr), 
//						uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr),rport);
//}

void atcmd_resp_remote(char *head, struct uip_conn *conn, uint8_t role, uip_ipaddr_t ip_raddr, uint16_t rport, uint16_t lport)
{
  #if 0 || ROLE1_TCP_LOG
  if (at_type.role == ROLE_TCP_DCLIENT) {
	/* SERVER
	 */
	if (conn) {
		sprintf(at_tmpstr, "%s remote server= %d.%d.%d.%d: %d localport %d", head,
						ip_raddr[0] & 0xff, ip_raddr[0] >> 8, 
						ip_raddr[1] & 0xff, ip_raddr[1] >> 8,
						rport, HTONS(conn->lport));
		atcmd_resp_cmd(at_tmpstr);
	}
	if (conn) {
		sprintf(at_tmpstr, "%s    (lastport=) %d", head,
					//(uip_hostaddr[0] & 0xff), ((uip_hostaddr[0] >> 8)),
					//(uip_hostaddr[1] & 0xff), ((uip_hostaddr[1] >> 8)),
					HTONS(conn->lport));
		atcmd_resp_cmd(at_tmpstr);
	}
  }
  #endif
  #if 1 || ROLE2_TCP_LOG
  if (at_type.role == ROLE_TCP_SCLIENT) {
	/* SERVER
	 */
	if (conn) {
		sprintf(at_tmpstr, "%s remote server= %d.%d.%d.%d: %d", head,
						ip_raddr[0] & 0xff, ip_raddr[0] >> 8, 
						ip_raddr[1] & 0xff, ip_raddr[1] >> 8,
						rport);
		atcmd_resp_cmd(at_tmpstr);
	}
	/* CLIENT
	 */
	if (conn) {
		sprintf(at_tmpstr, "%s    (lastport=) %d", head,
					//(uip_hostaddr[0] & 0xff), ((uip_hostaddr[0] >> 8)),
					//(uip_hostaddr[1] & 0xff), ((uip_hostaddr[1] >> 8)),
					HTONS(conn->lport));
		atcmd_resp_cmd(at_tmpstr);
	}
  }
  #endif
  
  #if ROLE3_UDP_LOG
	/* SERVER
	 */
//	if (conn == NULL) {
//		sprintf(at_tmpstr, "%s remote server= UDP %d.%d.%d.%d: %d (localport NOT %d)", head,
//						ip_raddr[0] & 0xff, ip_raddr[0] >> 8, 
//						ip_raddr[1] & 0xff, ip_raddr[1] >> 8,
//						rport, eeprom_show.ee_lastport);
//		atcmd_resp_cmd(at_tmpstr);
//		sprintf(at_tmpstr, "%s remote server= UDP %d.%d.%d.%d: %d (localport IS %d)", head,
//						ip_raddr[0] & 0xff, ip_raddr[0] >> 8, 
//						ip_raddr[1] & 0xff, ip_raddr[1] >> 8,
//						rport, HTONS(active_udp_tcpconn->lport));
//		atcmd_resp_cmd(at_tmpstr);
//	}
//	else {
//		sprintf(at_tmpstr, "%s    (XXX_bind=) %d.%d.%d.%d: %d", head,
//					(uip_hostaddr[0] & 0xff), ((uip_hostaddr[0] >> 8)),
//					(uip_hostaddr[1] & 0xff), ((uip_hostaddr[1] >> 8)),
//					lport);
//		atcmd_resp_cmd(at_tmpstr);
//	}
  #endif

  #if ROLE4_UDP_LOG || ROLE5_UDP_LOG || 1
	/* CLIENT
	 */
	if (at_type.role == ROLE_UDP_DCLIENT || at_type.role == ROLE_UDP_SCLIENT) {
		sprintf(at_tmpstr, "%s (%s %d.%d.%d.%d: %d)", head,
					role_config_string(at_type.role),
					(ip_raddr[0] & 0xff), ((ip_raddr[0] >> 8)),
					(ip_raddr[1] & 0xff), ((ip_raddr[1] >> 8)),
					lport);
		atcmd_resp_cmd(at_tmpstr);
	}
  #endif
}

#if 1
//#if 0
//#define SPRINT_WORDLEN_STR(wordlen) (wordlen == USART_WordLength_9b) ? "9" : "8"
//#define SPRINT_PARITY_STR(parity) (parity == USART_Parity_Even) ? "even" : (parity == USART_Parity_Odd) ? "odd" : "none"
//#define SPRINT_STOP_STR(stop) (stop == USART_StopBits_1) ? "1" : (stop == USART_StopBits_0_5) ? \
//		"0.5" : (stop == USART_StopBits_2) ?  "2" : (stop == USART_StopBits_1_5) ?  "1.5" : "unk"
//#endif

// ROLEMODE_STR moved to trans_strings.c

//[sys init call]

//[sys operating call]
//void display_flash_data8SrvName(uint32_t addr_s, uint32_t addr, uint32_t data)
//{
//  udp_print(".HINT flash %x.SrvName8, %2u, %8x\r\n", addr, (addr_s - StartAddress) >> 2, data);
//}
//void display_flash_data8SrvPath(uint32_t addr_s, uint32_t addr, uint32_t data)
//{
//  udp_print(".HINT flash %x.SrvPath8, %2u, %8x\r\n", addr, (addr_s - StartAddress) >> 2, data);
//}

//uint8_t dec_ok(char c) {
//	if (isdigit(c))
//		return 1;
//	return 0;
//}

//uint8_t hex_a_f_ok(char c) {
//	if (c >= 'a' && c <= 'f')
//		return 1;
//	if (c >= 'A' && c <= 'F')
//		return 1;
//	return 0;
//}
#endif

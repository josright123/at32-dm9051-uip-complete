/* Includes ------------------------------------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef __CC_ARM
extern int strcasecmp(const char *s1, const char *s2);
#endif

#include "uip.h"
#include "uip-split.h"
#include "clock.h"

#include "developer_conf.h"
#include "trans_level.h" //#include "at_opts.h" #include "connopts.h""
#include "trans_level2.h"
#include "trans_show.h"
#include "atcommand.h"
#include "dm9051.h"
#include "etherbridge.h"
#include "dataflash.h"
#include "dataflashdrv.h"
#include "dm9051_diag_n.h"
#include "hal_system.h"

uint8_t manualset_dns_srvip = 0;

static void handle_at_rdy(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atcmd_ready();
	} else
		atsmd_resp_command_err();
}

/*static*/ void handle_at_version(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atcmd_version();
		command_ok();
	} else
		atsmd_resp_command_err();
}

static void handle_at_restore(char *tmpstr) {
	atcmd_restore();
	atcmd_ready();
}

static void handle_at_rst(char *tmpstr) {
	(void) tmpstr;
	atcmd_request_reset();
}

static void handle_at_savep(char *tmpstr) {
	atcmd_savep();
	command_ok();
}

/*static*/ void handle_at_show(char *tmpstr) {
	atcmd_show_sys_msg(0);
	atcmd_show_role();
	atcmd_show(0);
	command_ok();
}

static void handle_at_showp(char *tmpstr) {
	atcmd_show_sys_msg(1);
	atcmd_show_role();
	atcmd_show(1); 
	command_ok();
}

static void handle_at_baud(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) { // only "baud"
		atcmd_resp_baud_mode(); //.atm_print("baud %d\r\n", at_type.baudrate);
		command_ok();
		return;
	} else {
		if (atoi_to_baud(tmpstr)) {
			atcmd_ready();
		} else
			atsmd_resp_command_err();
	}
}

static void handle_at_role(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atcmd_resp_tcpip_role(0);
		command_ok();
	} else if (atcmd_tcpip_role(tmpstr[0] - 0x30) && tmpstr[1] == 0) {
		atcmd_role_command(tmpstr[0] - 0x30);
		command_ok();
	} else
		atsmd_resp_command_err();
}

static void handle_at_dhcpc(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (strcasecmp_dhcpc_ok(tmpstr)) {
		atcmd_resp_dhcpc_mode(at_type.dhcpc_mode);
		command_ok();
	} else
		atsmd_resp_command_err();
}

//char *trans_strtok1_mac1(char *tmpstr, char *pattern) {
//	/* NOT NULL instead tmpstr,
//	   Do check now if tmpstr */
//	char *newstr = strtok(tmpstr, pattern);
//	if (!newstr) //加 !newstr NULL 防護，避免 newstr[0] crash
//		return NULL;
//	if (newstr[0] == 0x0d || newstr[0] == 0x0a || newstr[0] == 0x20)
//		return NULL;
//	return newstr;
//}

static void handle_at_mac(char *tmpstr) {
	//tmpstr = trans_strtok1_mac1(tmpstr, ":"); //trans_strtok1_mac1 instead of trans_strtok()
	tmpstr = trans_strtok(tmpstr, ":");
	
	if (strtol_mac_ok(tmpstr)) {
		atcmd_tcpip_mac(0);
		command_ok();
	} else 
		atsmd_resp_command_err();
}

static void handle_at_ip(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ".");
	atcmd_tcpip_ip(tmpstr);
	command_ok();
}

static void handle_at_gw(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ".");
	atcmd_tcpip_gw(tmpstr);
	command_ok();
}

static void handle_at_mask(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ".");
	atcmd_tcpip_mask(tmpstr);
	command_ok();
}

int lookup_command_table(char *tmpstr);
static const command_entry_t at_cmd_table[];

#if 0
void resp_config_support(void)
{
	atm_print("; config support with sub_command:\r\n");
	atm_print("; - config tcplport\r\n");
	atm_print("; - config tcpsconn\r\n");
	atm_print("; - config udplport\r\n");
	atm_print("; - config udplsconn\r\n");
	command_ok();
}
						
//uint16_t range_uip_port(uint16_t port) {
//	if(port > 65535) {
//		atcmd_resp_cmd("Port over 65536, set to 65535");
//		return 65535;
//	}
//	return port;
//}

void config_tcplport(void)
{
//	uint16_t lport;
//	atm_print("enter tcp listen port: ");
//	if (scanf("%hu", &lport) == 1) {
//		lport = range_uip_port(lport);
//		at_type.t_lport = lport; //dm_uip_port(tmpstr);
//		atcmd_tcpip_tcplport();
//	} else {
//		atsmd_resp_command_err();
//	}
}
void config_tcpsconn(void)
{
}
void config_udplport(void)
{
}
void config_udpsconn(void)
{
}
#endif

#if 0
//void resp_at_type(void)
//{
//		uint8_t txlen = sizeof(struct at_funcation); //strlen(uartTXstr);
//		char *uart_pTX = (char *) &at_type;
//		uint8_t i;
//		
//		hook_u_writeuart2('+');
//		for(i=0; i<txlen; i++) {
//			hook_u_writeuart2(uart_pTX[i]);	
//		}
//		atcmd_baseline();
//}

static void handle_at_gtype(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
		atm_print("Parsed_GTYPE %x,%x as: %s\r\n", g_u8RecData, tmpstr, tmpstr);
	} else {
		//atm_print("Parsed_GTYPE %x,%x as: %s\r\n", g_u8RecData, tmpstr, tmpstr);
		resp_at_type();
		command_ok();
	}
}

static void handle_at_config(char *tmpstr) {
	int i;
	atm_print("Config_In %x,%x as: %s\r\n", g_u8RecData, tmpstr, tmpstr);
	
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
		atm_print("Parsed_SUB %x,%x as: %s\r\n", g_u8RecData, tmpstr, tmpstr);
		
		i = lookup_command_table(tmpstr);
		atm_print("Parsed_SUB as: %d\r\n", i);
		
		if (i == 14) { //(!strcasecmp(tmpstr, at_cmd_table[14].cmd_name))
			atm_print("config_tcplport:\r\n");
			config_tcplport();
		} else 
		if (i == 16) {
			atm_print("config_tcpsconn:\r\n");
			config_tcpsconn();
		} else 
		if (i == 17) {
			atm_print("config_udplport:\r\n");
			config_udplport();
		} else 
		if (i == 19) {
			atm_print("config_udpsconn:\r\n");
			config_udpsconn();
		} else {
			sprintf(at_tmpstr, "Check:");
			atcmd_resp_cmd(at_tmpstr);
			resp_config_support();
		}
	} else {
		atm_print("Parsed %x,%x the end of config\r\n", g_u8RecData, tmpstr);
		resp_config_support();
	}
}

static void handle_at_diag(char *tmpstr) {
	int i;
	atm_print("Parsed_In %x,%x as: %s\r\n", g_u8RecData, tmpstr, tmpstr);
	
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
	atm_print("Parsed_SUB %x,%x as: %s\r\n", g_u8RecData, tmpstr, tmpstr);
	
	i = lookup_command_table(tmpstr);
	atm_print("Parsed_SUB as: %d\r\n", i);
	
	if (i == 14) { //(!strcasecmp(tmpstr, at_cmd_table[14].cmd_name))
		atm_print("config_tcplport:\r\n");
		config_tcplport();
	} else 
	if (i == 16) {
		atm_print("config_tcpsconn:\r\n");
		config_tcpsconn();
	} else 
	if (i == 17) {
		atm_print("config_udplport:\r\n");
		config_udplport();
	} else 
	if (i == 19) {
		atm_print("config_udpsconn:\r\n");
		config_udpsconn();
	} else {
		sprintf(at_tmpstr, "Check:");
		atcmd_resp_cmd(at_tmpstr);
		resp_config_support();
	}
	} else {
	atm_print("Parsed %x,%x the end of diag\r\n", g_u8RecData, tmpstr);
	}
}
#endif

static void resp_trans_len(uint16_t len)
{
	sprintf(at_tmpstr, "TRANS_LEN= %u", len);
	atcmd_resp_cmd(at_tmpstr);
	command_ok();
}

static void handle_trans_query(void)
{
	resp_trans_len(at_show.trans_len);
}

static void handle_trans_set(char *param)
{
	uint16_t len = dm_uip_port(param); //temp

	if (len > SEND_MAX_TRANS_LEN) {
		at_show.trans_len = SEND_MAX_TRANS_LEN;
		sprintf(at_tmpstr, "TRANS_LEN over %u, set to %u", SEND_MAX_TRANS_LEN, SEND_MAX_TRANS_LEN);
		atcmd_resp_cmd(at_tmpstr);
		return;
	}

	at_show.trans_len = len;
	resp_trans_len(at_show.trans_len);
}

static void handle_at_trans(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		handle_trans_query();
	} else {
		handle_trans_set(tmpstr);
	}
}


/* Command: status
 * This command designed is very special:
 * while running log, the role status DEBUG can show the operating udp_connected, OR tcp_connected value,
 * while command mode, in fact, the value of udp_connected, OR tcp_connected should be as zero (so can hit commands.)
 * so this command is meanning just could identical to "rdy" command in information quantity.
 */
static void handle_at_status(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		//atm_print("role %u(status) below:\r\n", at_type.role);
		//atm_print("\r\n");
		//atcmd_show_role();
		//_atcmd_role_status_debug(1); //DEBUG.Command."status"
		atm_print("\r\n");
		status_page(1);
		command_head();
		atm_print("\r\n");
		//_dbg _dm9006_capture_state_info();
		command_head();
		atm_print("\r\n");
		if ((at_type.role == 1 || at_type.role == 2) &&
			uip_ipaddr_cmp(at_type.tcp_raddr, uip_hostaddr)) {
			print_license("can't remote ip equ hostip, parameters wrong!!"); //can't
		}
		if (!is_license_avail(0)) {
			show_no_license();
		}
		atm_print("Total capture matched count: %u\r\n", dm9006_capture_matched_count());
	} else
		atsmd_resp_command_err();
}

static void handle_at_roler(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		uint8_t i, roler[6];

		//roler[5] = at_show.role;
		for (i = 0; i <= 6; i++) {
			roler[i] = at_show.role + i + 1;
			if (roler[i] >= 6)
				roler[i] -= 6;
		}

		//at_type.role, at_show.role;
		//atm_print("\r\n");
		//status_page(1);
		for (i = 0; i < 6; i++) {
			at_show.role = roler[i];
			atm_print("\r\n");
			atm_print("%u\r\n", i);
			status_page(1);
		}
	} else
		atsmd_resp_command_err();
}

// ret: 0 No license
// ret: 1 Has lincese
uint8_t is_license_avail(uint8_t show)
{
	#if ALWAYS_RANDOM == 0
	/* If no 'AT_u32Addr2_data'
	 * i.e. No increase value operation
	 * so license never expire!
	 */
	if (dm9051_is_dm9051a()) {
		return 1;
	}
	#endif

	#define SECT_LICENSE_COUNT	10
	uint32_t bc = Get_Read_AT_u32Addr2_data(StartAddress2);
	//uint32_t pt = ((bc + SECT_LICENSE_COUNT - 1)/SECT_LICENSE_COUNT)*SECT_LICENSE_COUNT;
	uint32_t pt = (((bc + SECT_LICENSE_COUNT)/SECT_LICENSE_COUNT)*SECT_LICENSE_COUNT) - 1;
	if (bc == (pt - 9)) { //(!(bc % SECT_LICENSE_COUNT)), 10, 100
		if (show) {
			//atm_print("[CTAddress2] %x, %x ~ %x\r\n", bc, bc + 1, pt);
			atm_print("On %02XH= %u, License expired, To ask davicom to offer next %u ~ %u boot permission\r\n", bc, bc, bc + 1, pt);
		}
		/* Using new offer license */
		//= part of: if (get_new_offer_flag()) 
		if (is_new_offer_flag()) {
			/* Go ... */
			/* Here the latest given license found, and be used!
			 * Go use and exhaust it, and clear the license flag.
			 */
			clear_new_offer_flag();
			return 1;
		}
		return 0;
	} else {
		if (show) {
			//atm_print("[CTAddress2] %x, %x ~ %x\r\n", bc, bc + 1, pt);
			atm_print("Trips %02XH= %u next %u ~ %u avail to boot\r\n", bc, bc, bc + 1, pt);
		}
		return 1;
	}
}

void show_license(void)
{
	is_license_avail(1);
}

void print_license(char *desc)
{
	uint32_t bc = Get_Read_AT_u32Addr2_data(StartAddress2);
	int zn;
	char zdash[10];
	
	memset(zdash, 0, sizeof(zdash));
	sprintf(zdash, "%lu", bc);
	zn = strlen(zdash);
	
	memset(zdash, 0, sizeof(zdash));
	//sprintf(zdash, "%s", "---");
	memset(zdash, '-', MIN(zn, sizeof(zdash)-1));

	//atcmd_resp_bc(bc);
	//atm_print("[CTAddress2] no license\r\n");
	atm_print("[----------%s]\r\n", zdash);
	atm_print("[BootCount %lu] %s\r\n", bc, desc);
	atm_print("[----------%s]\r\n", zdash);
}

void show_no_license(void)
{
	print_license("no license");
}

void show_valid_license(void)
{
//	atm_print("[----------] \r\n");
//	atm_print("[CTAddress2]  true license \r\n");
//	atm_print("[----------] \r\n");
	print_license("true license");
}

void offer_license(void)
{
	set_new_offer_flag();
}

static void handle_at_license(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atm_print("\r\n");
		show_license();
	} else
		atsmd_resp_command_err();
}

static void handle_at_poweron(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atm_print("\r\n");
		show_license();
		offer_license();
		atcmd_request_reset();
	} else
		atsmd_resp_command_err();
}

static void handle_at_connects(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atm_print("\r\n");
		show_connects_page();
	} else
		atsmd_resp_command_err();
}

static void handle_at_dumps(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		event_show_active_data();
	} else
		atsmd_resp_command_err();
}

static void handle_at_explorep(char *tmpstr)
{
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		event_expllore_active_data();
	} else
		atsmd_resp_command_err();
}

static void handle_at_tcplport(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
		at_type.t_lport = dm_uip_port(tmpstr);
		if(at_type.role != ROLE_TCP_SERVER)
			atcmd_tcpip_role_err7(ROLE_TCP_SERVER);
		else
			atcmd_tcpip_tcplport();
	} else {
		atcmd_resp_listen("tcp", at_type.t_lport);
		command_ok();
	}
}

static void handle_at_udplport(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
		/* must right role for this command
		 */
		if (at_type.role == ROLE_UDP_SERVER) {
			at_type.u_lport = dm_uip_port(tmpstr);
			udp_server_init(); //handle_at_udplport(): atcmd_tcpip_udplport();
			command_ok();
		} else {
			//error role action
			atcmd_should_in_role(7, ROLE_UDP_SERVER);
			//not current role
			atcmd_now_is_role();
			//current is role %d
			atcmd_show_role_introduction(); //role3_resp_listen();
		}
	} else {
		atcmd_resp_listen("udp", at_type.u_lport);
		command_ok();
	}
}

static void handle_at_tcpdconn(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ". \r\n");
	if (tmpstr) {
		if (at_type.role == ROLE_TCP_DCLIENT) {
			/* Add "tcpdconn go" support
			 */
			if(!strcasecmp(tmpstr, "GO")) {
				/* as well as to "tcpdconn $IP:$RPORT"
				 */
				atm_print("[GO]\r\n");
				boot_start = TRUE; //manual start, for auto connect after reset.
				atcmd_tcpip_tcpconn();
				//if (at_type.role == ROLE_TCP_DCLIENT) {
				set_timer_tcp_reconnect("tcpdconn-go-reconn"); /* Role 2, Make it re-try if NOT established! */
				//}
				//_command_stamp();
				//_command_ok();
			} else {
				atm_print("[Config]\r\n");
				atoi_connect_ip(tmpstr, &at_type.tcp_raddr, &at_type.tcp_rport);
				boot_start = TRUE; //manual start, for auto connect after reset.
				atcmd_tcpip_tcpconn();
				//if (at_type.role == ROLE_TCP_DCLIENT) {
				set_timer_tcp_reconnect("tcpdconn-param-reconn"); /* Role 2, Make it re-try if NOT established! */
				//}
				//_command_ok();
			}
		} else {
			atcmd_tcpip_role_err7(ROLE_TCP_DCLIENT);
		}
	} else {
		sprintf(at_tmpstr, "TCP Dynamic CONN= %d.%d.%d.%d: %d",
		uip_ipaddr1(at_type.tcp_raddr), uip_ipaddr2(at_type.tcp_raddr),
				uip_ipaddr3(at_type.tcp_raddr), uip_ipaddr4(at_type.tcp_raddr),
				at_type.tcp_rport);
		atcmd_resp_cmd(at_tmpstr);
		command_ok();
	}
}

static void handle_at_tcpsconn(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ". \r\n");
	if (tmpstr) { 
		if(at_type.role == ROLE_TCP_SCLIENT) {
			//
			// if(!strcasecmp(tmpstr, "GO")) { } not added, yet.
			//
			atoi_connect_ip(tmpstr, &at_type.tcp_raddr, &at_type.tcp_rport);
			atcmd_savep();
			atcmd_resp_rst(); //.rst
			command_ok();
		} else {
			atcmd_tcpip_role_err7(ROLE_TCP_SCLIENT);
		}
	} else {
		sprintf(at_tmpstr, "TCP Static CONN= %d.%d.%d.%d: %d", uip_ipaddr1(at_type.tcp_raddr), uip_ipaddr2(at_type.tcp_raddr),
							uip_ipaddr3(at_type.tcp_raddr), uip_ipaddr4(at_type.tcp_raddr), at_type.tcp_rport);
		atcmd_resp_cmd(at_tmpstr);
		command_ok();
	}
}

/* command: "UDPDCONN"
 */
static void handle_at_udpdconn(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ". \r\n");
	if (tmpstr) {
		if (at_type.role == ROLE_UDP_DCLIENT) {
			/* Add "udpdconn go" support
			 */
			if(!strcasecmp(tmpstr, "GO")) {
				/* No modify */
				atm_print("[GO]\r\n");
				atcmd_tcpip_udpconn(ROLE_UDP_DCLIENT);
				//_command_ok();
			} else {
				/* Modify */
				atm_print("[Config]\r\n");
				atoi_connect_ip(tmpstr, &at_type.udp_raddr, &at_type.udp_rport);
//			#if 1
//				at_show = at_type; // to review for all!!
//			#endif
				atcmd_tcpip_udpconn(ROLE_UDP_DCLIENT);
				//_command_ok();
			}
		} else {
			atcmd_tcpip_role_err7(ROLE_UDP_DCLIENT);
		}
	} else {
		sprintf(at_tmpstr, "UDP Dynamic CONN= %d.%d.%d.%d: %d", uip_ipaddr1(at_type.udp_raddr), uip_ipaddr2(at_type.udp_raddr),
							uip_ipaddr3(at_type.udp_raddr), uip_ipaddr4(at_type.udp_raddr), at_type.udp_rport);
		atcmd_resp_cmd(at_tmpstr);
		command_ok();
	}
}

static void handle_at_udpsconn(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ". \r\n");
	if (tmpstr) {
		if(at_type.role == ROLE_UDP_SCLIENT) {
			if(!strcasecmp(tmpstr, "GO")) {
				/* similiar to "udpdconn go", extra-handler logically
				 */
				atm_print("[GO]\r\n");
				atm_print("[similiar to \"udpdconn go\", by \"role 5\"\r\n");
				atcmd_tcpip_udpconn(ROLE_UDP_SCLIENT);
				command_ok();
			} else {
				atm_print("[Config]\r\n");
				atoi_connect_ip(tmpstr, &at_type.udp_raddr, &at_type.udp_rport);
				atcmd_savep();
				atcmd_resp_rst(); //.rst
			}
		} else {
			/* must current 'udpsconn' */
			atcmd_tcpip_role_err7(ROLE_UDP_SCLIENT);
		}
	} else {
		/* allow show current 'udpsconn' */
		sprintf(at_tmpstr, "UDP Static CONN= %d.%d.%d.%d: %d", uip_ipaddr1(at_type.udp_raddr), uip_ipaddr2(at_type.udp_raddr),
							uip_ipaddr3(at_type.udp_raddr), uip_ipaddr4(at_type.udp_raddr), at_type.udp_rport);
		atcmd_resp_cmd(at_tmpstr);
		command_ok();
	}
}

static void handle_at_dnsc(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
		if(!strcasecmp(tmpstr, "ON")) {
			at_type.dns_mode = 1;
			atcmd_dnsc_mode(1);
			command_ok();
		} else if(!strcasecmp(tmpstr, "OFF")) {
			at_type.dns_mode = 0;
			atcmd_dnsc_mode(0);
			manualset_dns_srvip = 0;
			at_type.dns_saddr[0] = 0;
			at_type.dns_saddr[1] = 0;
			at_type.dns_srvport = 0;
			command_ok();
		}
	} else {
		atcmd_dnsc_mode(at_type.dns_mode);
		command_ok();
	}
}

static void handle_at_srvip(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, ".");
	if (tmpstr) {
		at_type.dns_saddr[0] = atoi(tmpstr);
		tmpstr = strtok(NULL, ".");
		if(tmpstr) at_type.dns_saddr[0] |= (atoi(tmpstr) << 8);
		tmpstr = strtok(NULL, ".");
		if(tmpstr) at_type.dns_saddr[1] = atoi(tmpstr);
		tmpstr = strtok(NULL, " \r\n");
		if(tmpstr) at_type.dns_saddr[1] |= (atoi(tmpstr) << 8);

		manualset_dns_srvip = 1;
		atcmd_dns_srvip();
	} else {
		sprintf(at_tmpstr, "DNS Server IP= %d.%d.%d.%d", uip_ipaddr1(at_type.dns_saddr), uip_ipaddr2(at_type.dns_saddr),
							uip_ipaddr3(at_type.dns_saddr), uip_ipaddr4(at_type.dns_saddr));
		atcmd_resp_cmd(at_tmpstr);
		command_ok();
	}
}

char *gt_tmpstr;
char *gt_tmpstrX;

static char *gt_strtok(char *pattern) {
	/* NULL instead tmpstr,
	   Need check if tmpstr */
	char *newstr = strtok(NULL, pattern);
	if (!newstr)
		return NULL;
//	if (newstr[0] == 0x0d || newstr[0] == 0x0a || newstr[0] == 0x20)
//		return NULL;
	return newstr;
}

static void handle_at_srvname(char *tmpstr) {
	gt_tmpstr = trans_strtok(NULL, ": \r\n");
	if (gt_tmpstr) {
		memset(&at_type.dns_srvname[0], 0, 32);
		strcpy(&at_type.dns_srvname[0], gt_tmpstr);
		gt_tmpstrX = gt_strtok(" \r\n");
		if (gt_tmpstrX) {
			at_type.dns_srvport = atoi(gt_tmpstrX);
		}
	}
	atcmd_resp_srvname(&at_type, 1);
	command_ok();
}

static void handle_at_keepalive(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (tmpstr) {
		if(!strcasecmp(tmpstr, "ON")) {
			if((at_type.role == ROLE_TCP_SERVER) || (at_type.role == ROLE_TCP_DCLIENT) 
				|| (at_type.role == ROLE_TCP_SCLIENT)){
				atcmd_tcpip_keepalive(1);
			}else{
				atcmd_resp_cmd("Keepalive only support TCP...");
				atcmd_tcpip_keepalive(0);
			}
			command_ok();
		}else if(!strcasecmp(tmpstr, "OFF")) {
			atcmd_tcpip_keepalive(0);
			command_ok();
		} else {
			atcmd_tcpip_keepalive(ATTYPE_USR_MODE(keepalive_mode)); //(at_type.keepalive_mode);
			sprintf(at_tmpstr, "Usage: keepalive on/off");
			atcmd_resp_cmd(at_tmpstr);
	}
	} else {
		atcmd_tcpip_keepalive(ATTYPE_USR_MODE(keepalive_mode)); //(at_type.keepalive_mode);
		command_ok();
	}
}

static void handle_at_kaconfig(char *tmpstr) {
	tmpstr = trans_strtok(tmpstr, " \r\n");
	if (!tmpstr) {
		atcmd_tcpip_keepalive_config();
		command_ok();
	} else {
		at_type.keepalive_no_data_period = atoi(tmpstr);
		tmpstr = strtok(NULL, " \r\n");
		at_type.keepalive_send_period = atoi(tmpstr);
		tmpstr = strtok(NULL, " \r\n");
		at_type.keepalive_send_count = atoi(tmpstr);
		atcmd_tcpip_keepalive_config();
		command_ok();
	}
}

static void handle_at_help(char *tmpstr);

static const command_entry_t at_cmd_table[] = {
	{"RDY", handle_at_rdy}, //0
	{"VERSION", handle_at_version},
	{"RESTORE", handle_at_restore},
	{"RST", handle_at_rst},
	{"SAVEP", handle_at_savep},
	{"SHOW", handle_at_show},
	{"SHOWP", handle_at_showp},
	{"BAUD", handle_at_baud},

	{"ROLE", handle_at_role},  //8
	{"DHCPC", handle_at_dhcpc},
	{"MAC", handle_at_mac},
	{"IP", handle_at_ip},
	{"GW", handle_at_gw},
	{"MASK", handle_at_mask},
	{"TCPLPORT", handle_at_tcplport}, //14
	{"TCPDCONN", handle_at_tcpdconn},
	{"TCPSCONN", handle_at_tcpsconn}, //16
	{"UDPLPORT", handle_at_udplport}, //17
	{"UDPDCONN", handle_at_udpdconn},
	{"UDPSCONN", handle_at_udpsconn}, //19

	{"DNSC", handle_at_dnsc}, //20
	{"SRVIP", handle_at_srvip},
	{"SRVNAME", handle_at_srvname},
	{"KEEPALIVE", handle_at_keepalive},
	{"KACONFIG", handle_at_kaconfig}, //24
	/* add.with.yicheng */
	{"HELP", handle_at_help}, //25
//	{"CONFIG", handle_at_config}, //26
//	{"GTYPE", handle_at_gtype}, //27
//	{"DIAG", handle_at_diag}, //28
	{"TRANS", handle_at_trans}, //29
	{"STATUS", handle_at_status}, //30
	{"CONNECTS", handle_at_connects}, //31
	{"DUMPS", handle_at_dumps}, //32
//	{"EXPLOREP", handle_at_explorep}, //33
	{"EXPLORE", handle_at_explorep}, //34
	{"ROLER", handle_at_roler}, //35
	{"LICENSE", handle_at_license}, //36
	{"POWERON", handle_at_poweron}, //37
};
#define AT_CMD_COUNT (sizeof(at_cmd_table) / sizeof(at_cmd_table[0]))

static void handle_at_help(char *tmpstr) {
	int i;
	atcmd_version();
	atcmd_resp_cmd("Available AT Commands:");
	for (i = 0; i < AT_CMD_COUNT; i++) {
		sprintf(at_tmpstr, "  %s", at_cmd_table[i].cmd_name);
		atcmd_resp_cmd(at_tmpstr);
	}
	command_ok();
}

int lookup_command_table(char *tmpstr)
{	
	//int len = strlen(tmpstr);
	//atm_print("strlen %lu\r\n", len);
	int i = 0;
	//dump_data1((uint8_t *) tmpstr, len+1);
	//dump_data1((uint8_t *) at_cmd_table[i].cmd_name, len+1);
	if (!strcasecmp(tmpstr, at_cmd_table[i].cmd_name)) { 
		return 0;
	}
		
	for (i = 1; i < AT_CMD_COUNT; i++) {
		if (!strcasecmp(tmpstr, at_cmd_table[i].cmd_name)) {
			return i;
		}
	}
	return -1;
}

void at_command_handler(char *tmpstr)
{
	//uint8_t ret = 0;
	if (tmpstr) {
		atm_print("\r\n");
		atm_print(". . . . . . . [%s] . . . . . . . .\r\n", tmpstr);
		do {
			int i = lookup_command_table(tmpstr);
			if (i >= 0) {
					at_cmd_table[i].handler(tmpstr);
					//ret = 1;
					return;
			}
		} while(0);
	}

	//No AT CMD token
	/* Make it auto submit command,
	 * So here resp command error will be NO way.
	 */
	if (!tmpstr) 
		atsmd_resp_command_err();

	//Unknown AT CMD
	//if (ret == 0) {}
	atm_print(". . . . . . . cmd error delimi . . . . . . . .\r\n"); //deliminator
	command_ok();
}

uint8_t at_process_command_string(char *cmdBuf) //(char *tmpstr)
{
	char *tmpstr;
	
	if (cmdBuf[0] == '\r' && gt_u32comRbytes == 1) {
		atm_print("\r\n"); //linefeed
		return 0;
	}
	
	tmpstr = strtok(cmdBuf, " \r\n");
	at_command_handler(tmpstr);
	return 0; //ret;
}



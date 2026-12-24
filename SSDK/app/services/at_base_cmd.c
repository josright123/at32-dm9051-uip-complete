//#include "System_Init.h"
#include "stdio.h"
#include "string.h"
#include <stdlib.h>
#include <ctype.h>

//#include "mh22xx.h"

#include "developer_conf.h"
//#include "mh2203_board.h"
#include "atcommand.h"
#include "trans_level.h"
#include "trans_strings.h"
#include "dm9051.h"
#include "dm9051.h"
#include "dataflash.h"
#include "dataflashdrv.h"
#include "hal_system.h"

extern struct uip_eth_addr uip_ethaddr;

//#define FMC_IAP_PROGARM_ADDR  0x08000000 // MCU reset to start address
//typedef void (*iapfun)(void); // define function type
//typedef void (FUNC_PTR)(void);
//iapfun jump_defapp;

#ifdef CUS_TEST
uint8_t showp_read_flag = 0;
#endif //CUS_TEST

#if 0
//char show_role[AT_ROLESTR_LEN];
#endif
#if 0
// AT Show Rank 
//struct at_showrank
//{
//	/* Switch DHCP Client Mode ON/OFF*/
//	uint8_t dhcpc_mode;
//	/* TCP and UDP Applicaiton Mode */
//	uint8_t role;
//	/* Keep alive switch */
//	uint8_t keepalive_mode;
//	/* DNS Server IP */
//	uint8_t dns_mode;
//	/* Setup Transparent lenght */
//	uint16_t trans_len;
//	uint8_t  macaddr[6];
//	/* Host IP, netmask, Getwau */
//	uip_ipaddr_t hostip;
//	uip_ipaddr_t hostmask;
//	uip_ipaddr_t hostgw;
//	/* TCP Server Listen Port */
//	uint16_t t_lport;
//	/* TCP Client Connect Remote Address & Port */
//	uip_ipaddr_t tcp_raddr;
//	uint16_t tcp_rport;
//	/* UDP Listen Port */
//	uint16_t u_lport;
//	/* UDP Client Remote Address & Remote Port */
//	uip_ipaddr_t udp_raddr;
//	uint16_t udp_rport;
//	/* DNS Server IP */
//	uip_ipaddr_t dns_saddr;    //DNS Server IP
//	char dns_srvname[32]; //DNS Server Name
//	uint16_t _dns_srvport;        //manual setup _server port
//	/* Setup Baudrate */
//	uint32_t baudrate;
//	uint8_t wordlen;
//	uint8_t parity;
//	uint8_t stop;
//	uint16_t autoload;
//	uint16_t pincontrol;
//	uint16_t wakeupcontrol2;
//	uint8_t  control3;
//	uint16_t vid;
//	uint16_t pid;
//	// Temp 
//	uip_ipaddr_t tmpraddr;
//	uint16_t tmprport;
//};
//static struct at_showrank at_show;
#else
struct at_tempshow
{
	/* Temp */
	uip_ipaddr_t tmpraddr;
	uint16_t tmprport;
};
static struct at_tempshow temp_show;

//struct at_funcation at_show;
//struct eeprom_funcation eeprom_show;

static uint8_t atcmd_is_dec_token(const char *s)
{
	if (!s || !*s)
		return 0;

	while (*s) {
		if (!isdigit((unsigned char)*s))
			return 0;
		s++;
	}

	return 1;
}

static uint8_t atcmd_parse_u8_dec(const char *s, uint8_t *out)
{
	char *endp;
	unsigned long v;

	if (!out || !atcmd_is_dec_token(s))
		return 0;

	v = strtoul(s, &endp, 10);
	if ((endp == s) || (*endp != '\0') || (v > 255UL))
		return 0;

	*out = (uint8_t)v;
	return 1;
}

static uint8_t atcmd_parse_mac_byte(const char *s, uint8_t *out)
{
	char *endp;
	unsigned long v;

	if (!s || !out || !trans_mac_ok((char *)s))
		return 0;

	v = strtoul(s, &endp, 16);
atm_print("mbyte s:%s v:%02lx endp[0]:%02x eq:%d gt:%d\r\n",
	s, v, (unsigned char)*endp, (endp == s), (v > 0xFFUL));
	//if ((endp == s) || (*endp != '\0') || (v > 0xFFUL))
	if ((endp == s) || (*endp != '\0' && *endp != '\r') || (v > 0xFFUL))
		return 0;

	*out = (uint8_t)v;
	return 1;
}
#endif

void atcmd_resp_connect_timeout(uip_ipaddr_t *ipaddr, uint16_t rport)
{
	if (!ipaddr)
		return;

	 snprintf(at_tmpstr, AT_TMPSTR_LEN, "Bridge connect to %d.%d.%d.%d: %u timeout...",
		uip_ipaddr1(ipaddr),uip_ipaddr2(ipaddr),uip_ipaddr3(ipaddr),uip_ipaddr4(ipaddr),
		rport);
	 atcmd_resp_cmd(at_tmpstr);

	 udp_print("%s\r\n", at_tmpstr);
//	 sprintf(at_tmpstr, "Remote conn port %u", rport);
//	 atcmd_resp_cmd(at_tmpstr);
}

/**
 * atcmd_baud(): Set AT UART baudrate & wordlen & stop & parity.
 * AT command: BAUD 19200 8 0 1
 *	STOP:
 *		0 = UART_STOP_BIT_1 (default)
 *		1 = UART_STOP_BIT_1_5
 *		2 = UART_STOP_BIT_2
 *	PARITY:
 *		0 = UART_PARITY_NONE	(default)
 *		1 = UART_PARITY_ODD
 *		2 = UART_PARITY_EVEN
 *		3 = UART_PARITY_MARK
 *		4 = UART_PARITY_SPACE
 *	WORDLEN:
 *		0 = UART_WORD_LEN_5
 *		1 = UART_WORD_LEN_6
 *		2 = UART_WORD_LEN_7
 *		3 = UART_WORD_LEN_8 (default)
 */
static uint8_t atcmd_baudrate_ok(uint32_t baudrate)
{
	return baudrate == 4800 || baudrate == 9600 || baudrate == 14400 ||
		baudrate == 19200 || baudrate == 38400 || baudrate == 57600 ||
		baudrate == 115200 || baudrate == 230400 || baudrate == 460800 ||
		baudrate == 921600;
}

uint8_t param_baud_ok(void) {
	if (!atcmd_baudrate_ok(at_show.baudrate))
			return 0;
	if (
#if 0
//		at_show.wordlen != 5 &&
//		at_show.wordlen != 6 &&
//		at_show.wordlen != 7 &&
		at_show.wordlen != 7 &&
		//at_show.wordlen != 9 &&
#endif
		at_show.wordlen != 8
		)
			return 0;
	if (at_show.parity != 0 &&
		at_show.parity != 1 &&
		at_show.parity != 2 
		)
			return 0;
	if (at_show.stop != 1 &&
		at_show.stop != 2 
		//&& at_show.stop != 3 
		)
			return 0;
#if 0
	if (at_show.wordlen == 7 && at_show.parity == 0) {
		return 0;
	}
#endif
	return 1;
}

void atcmd_resp_baud_mode(void) {
	display_baud_mode(at_show.baudrate, at_show.wordlen ,at_show.parity, at_show.stop);
}

#if 0
void atcmd_baud(void)
{		
#if 0
//		switch(at_type.wordlen) {
//			case 5:
//				mwordlen = UART_WORD_LEN_5;
//				break;
//			case 6:
//				mwordlen = UART_WORD_LEN_6;
//				break;
//			case 7:
//				mwordlen = UART_WORD_LEN_7;
//				break;
//			case 8:
//				mwordlen = UART_WORD_LEN_8;
//				break;
//		}

		switch(at_type.parity) {
			case 0:
				mparity = UART_PARITY_NONE;
				break;
			case 1:
				mparity = UART_PARITY_ODD;
				break;
			case 2:
				mparity = UART_PARITY_EVEN;
				break;
			case 3:
				mparity = UART_PARITY_MARK;
				break;
			case 4:
				mparity = UART_PARITY_SPACE;
				break;
		}

		switch(at_type.stop){
			case 1:
				mstop = UART_STOP_BIT_1;
			break;
			case 2:
				mstop = UART_STOP_BIT_1_5;
			break;
			case 3:
				mstop = UART_STOP_BIT_2;
			break;
		}
#endif //0
		//Let user explicity manual operate "savep" is better!
		//atcmd_savep();
}
#endif

#if 0
//char *make_role_msg(void)
//{
//	sprintf(show_role, "(%s)", role_desc_string(at_type.role));
//	return show_role;
//}
#endif

void atcmd_role_command(uint8_t role)
{	
	at_type.role = role;
	
	atcmd_resp_tcpip_role(1); 
}

/**
 * atcmd_show_sys_msg(): Display System setup message
 * state:
 *  			0 : Display current system setup value
 *				1 : Display write to DataFlash parameter value
 * AT command: SHOW or SHOWP
 */
uint8_t strcasecmp_dhcpc_ok(char *tmpstr)
{
	if (!tmpstr)
		return 1; // only "baud"
	if(!strcasecmp(tmpstr, "ON")) {
		dhcp_net_set_mode(1); //at_type.dhcpc_mode = 1; //atcmd_tcpip_dhcpc(1);
		return 1;
	}else if(!strcasecmp(tmpstr, "OFF")) {
		dhcp_net_set_mode(0); //at_type.dhcpc_mode = 0; //atcmd_tcpip_dhcpc(0);
		return 1;
	}
	return 0;
}

uint8_t atoi_to_baud(char *tmpstr)
{
	uint32_t baudrate = at_show.baudrate;
	uint8_t wordlen = at_show.wordlen;
	uint8_t parity= at_show.parity;
	uint8_t stop= at_show.stop;

	//if (!tmpstr)
	//	return 1; // only "baud"
	if (!tmpstr)
		return 0;

	if (atcmd_is_dec_token(tmpstr)) {
		at_show.baudrate = atoi(tmpstr);;
		tmpstr = strtok(NULL, " \r\n");
		if (atcmd_is_dec_token(tmpstr)) {
			at_show.wordlen = atoi(tmpstr);
			tmpstr = strtok(NULL, " \r\n");
			if (atcmd_is_dec_token(tmpstr)) {
				at_show.parity = atoi(tmpstr);
				tmpstr = strtok(NULL, " \r\n");
				if (atcmd_is_dec_token(tmpstr)) {
					at_show.stop = atoi(tmpstr);
					/* Setup Baudrate */
//					at_show.baudrate= at_type.baudrate;
//					at_show.wordlen= at_type.wordlen;
//					at_show.parity= at_type.parity;
//					at_show.stop= at_type.stop;
					if (param_baud_ok()) {
						at_type.baudrate= at_show.baudrate;
						at_type.wordlen= at_show.wordlen;
						at_type.parity= at_show.parity;
						at_type.stop= at_show.stop;
						return 1;
					} else {
						atm_print("Command: baud 'baudrate' 'wordlen' 'perity' 'stop'\r\n");
						atm_print("Current baudrate %lu: supported values are "
								"4800, 9600, 14400, 19200, 38400, 57600, "
								"115200, 230400, 460800, 921600\r\n",
							(unsigned long)baudrate);
						atm_print("Current  wordlen %u: must be 8\r\n",
							(unsigned int)wordlen);
						atm_print("Current  parity %u: must be 0, 1 or 2\r\n",
							(unsigned int)parity);
						atm_print("Current  stop %u: must be 1 or 2\r\n",
							(unsigned int)stop);
						if (!atcmd_baudrate_ok(at_show.baudrate)) {
							atm_print("Invalid baudrate %lu: supported values are "
								"4800, 9600, 14400, 19200, 38400, 57600, "
								"115200, 230400, 460800, 921600\r\n",
								(unsigned long)at_show.baudrate);
						}
						if (at_show.wordlen != 8)
							atm_print("Invalid wordlen %u: must be 8\r\n",
								(unsigned int)at_show.wordlen);
						if (at_show.parity > 2)
							atm_print("Invalid parity %u: must be 0, 1 or 2\r\n",
								(unsigned int)at_show.parity);
						if (at_show.stop != 1 && at_show.stop != 2)
							atm_print("Invalid stop %u: must be 1 or 2\r\n",
								(unsigned int)at_show.stop);
					}
				}
			}
		}
	}

	at_show.baudrate= baudrate;
	at_show.wordlen= wordlen;
	at_show.parity= parity;
	at_show.stop= stop;
	return 0;
}

uint8_t strtol_mac_ok(char *tmpstr)
{
	uint8_t mac[6];
	uint8_t i;

	if (!tmpstr)
		return 1; // only "mac"

if (tmpstr)
atm_print("strtol_mac_ok.s :%s\r\n", tmpstr);

	if (!strcasecmp(tmpstr, "mac")) //if (tmpstr..)
		return 1; // only "mac"

	for (i = 0; i < 6; i++) {
if (tmpstr)
atm_print("strtol_mac_ok.%u :%s\r\n", i, tmpstr);
		if (!atcmd_parse_mac_byte(tmpstr, &mac[i]))
			return 0;

		tmpstr = strtok(NULL, ": \r\n");
if (tmpstr)
atm_print("after.%u :%s\r\n", i, tmpstr);
	}

	if (dm9051_set_mac(mac)) {
	//.	memcpy(eeprom_show.macaddr, mac, sizeof(mac));
	//.	memcpy(eeprom_type.macaddr, mac, sizeof(mac));
		memcpy(eeprom_type.macaddr, mac, sizeof(mac));
		memcpy(uip_ethaddr.addr, mac, sizeof(mac));
		return 1;
	}
	atcmd_resp_cmd("Invalid mac address error...!!!");
	return 0;
}

void atoi_connect_ip(char *tmpstr, uip_ipaddr_t *raddr, uint16_t *rport)
{
	char *tmpstr2;
	char *tmpstr3;
	char *tmpstr4;
	char *portstr;
	uint8_t ip0;
	uint8_t ip1;
	uint8_t ip2;
	uint8_t ip3;
	uip_ipaddr_t iptmp;

	if (!tmpstr || !raddr || !rport)
		return;

	tmpstr2 = strtok(NULL, ".");
	tmpstr3 = strtok(NULL, ".");
	tmpstr4 = strtok(NULL, ":");
	portstr = strtok(NULL, " \r\n");

	if (!atcmd_parse_u8_dec(tmpstr, &ip0) ||
		!atcmd_parse_u8_dec(tmpstr2, &ip1) ||
		!atcmd_parse_u8_dec(tmpstr3, &ip2) ||
		!atcmd_parse_u8_dec(tmpstr4, &ip3) ||
		!portstr)
		return;

	iptmp[0] = (uint16_t)ip0 | ((uint16_t)ip1 << 8);
	iptmp[1] = (uint16_t)ip2 | ((uint16_t)ip3 << 8);
	uip_ipaddr_copy(temp_show.tmpraddr, iptmp);
	uip_ipaddr_copy(raddr, temp_show.tmpraddr);

//	temp_show.tmprport = at_show.tmprport;
//	*rport = temp_show.tmprport;
	*rport = dm_uip_port(portstr);
}

void atsmd_resp_command_err(void)
{
	atcmd_resp_cmd("AT command error...!!!");
	/* udp case */
	if ((at_type.role == ROLE_UDP_SERVER ||
		at_type.role == ROLE_UDP_DCLIENT ||
		at_type.role == ROLE_UDP_SCLIENT) &&
		udp_connected == UPDATE_UDP_NULL) {
		atm_print("  (ROLE %u, %s Stopped, 'RST' or use role %u to trans data)\r\n",
			at_type.role, role_config_string(at_type.role), ROLE_UDP_DCLIENT);
		command_ok();
	}
}

void atcmd_show_sys_msg(uint8_t state)
{
/* Was state == 1, loadp
 */
 
/* Is STATE == 1, showp
 */
		//uip_ipaddr_t ipaddr;
		//.atcmd_baseline(); //atcmd_resp_cmd(" ");

		/* STATE == 0, show
		 */
		Copy_AT_Type_to_Show(); //prepare //at_show = at_type; //eeprom_show = eeprom_type;
		
		/* STATE == 1, show
		 */
		if(state == 1){
#ifdef CUS_TEST
			showp_read_flag = 1;
#endif //CUS_TEST
			//=Show_AT_DataFlash();
			atcmd_resp_cmd("--- Display flash parameters ---+");
			event_load_active_data(EVENT_SILENCE_LOAD); //Read_AT_Show_DataFlash_Quiet();
		}
}

void atcmd_set_baud_msg(void) {
		at_show.baudrate= at_type.baudrate;
		at_show.wordlen= at_type.wordlen;
		at_show.parity= at_type.parity;
		at_show.stop= at_type.stop;
}

void net_ctrl_udp_connect(struct uip_udp_conn *conn)
{
	atm_print(" #NET-CTRL: %s (%d.%d.%d.%d rport %u lport %u)\r\n",
		conn->appstate.udp_conn_name,
		uip_ipaddr1(conn->ripaddr), uip_ipaddr2(conn->ripaddr),
		uip_ipaddr3(conn->ripaddr), uip_ipaddr4(conn->ripaddr),
		HTONS(conn->rport), HTONS(conn->lport));
//	atm_print(" #NET-CTRL: %s (%d.%d.%d.%d rport %u lport %u)\r\n",
//		echo_conn->appstate.udp_conn_name,
//		uip_ipaddr1(echo_conn->ripaddr), uip_ipaddr2(echo_conn->ripaddr),
//		uip_ipaddr3(echo_conn->ripaddr), uip_ipaddr4(echo_conn->ripaddr),
//		HTONS(echo_conn->rport), HTONS(echo_conn->lport));
//	atm_print(" #NET-CTRL: %s (%d.%d.%d.%d rport %u lport %u)\r\n",
//		log_udp_conn->appstate.udp_conn_name,
//		uip_ipaddr1(log_udp_conn->ripaddr), uip_ipaddr2(log_udp_conn->ripaddr),
//		uip_ipaddr3(log_udp_conn->ripaddr), uip_ipaddr4(log_udp_conn->ripaddr),
//		HTONS(log_udp_conn->rport), HTONS(log_udp_conn->lport));
}

void atcmd_show_role(void)
{
	display_role(at_show.role);
}

void net_stat_role(void)
{
	atm_print(" #NET-STAT: ROLE= %d\r\n", at_show.role);
}

void net_stat_hostip(void)
{
	uip_ipaddr_t ipaddr;		
	uip_gethostaddr(ipaddr); //at_type.hostip
	atm_print(" #NET-STAT: HOSTIP= %d.%d.%d.%d\r\n",
		uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr), 
		uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
}

static uint8_t atcmd_savep_role_blocked(void)
{
	if ((at_type.role == ROLE_TCP_DCLIENT) || (at_type.role == ROLE_UDP_DCLIENT))
		return 1;

	return 0;
}

static uint8_t atcmd_savep_need_reset(void)
{
	if (at_type.role == ROLE_UDP_SERVER)
		return 1;

	if ((at_type.role == ROLE_TCP_SCLIENT) || (at_type.role == ROLE_UDP_SCLIENT))
		return 1;

	return 0;
}

void savep_operation(void)
{
	//=Write_AT_DataFlash();	//savep
		Copy_AT_Type_to_Show();
		event_write_active_data(); //Write_AT_Show_DataFlash
}

void savep_debug(void)
{
	uint8_t mflag;

//	//=Write_AT_DataFlash();	//savep
//		Copy_AT_Type_to_Show();
//		event_write_active_data(); //Write_AT_Show_DataFlash

	#if 1
	//read
	mflag = event_load_active_data(EVENT_LOGGING_LOAD); //detect_load_at_dataflash();
	if(mflag == 2){ // DataFlash is empty
		atm_print("%s _Read_AT_DataFlash() fail, atcmd_restore()\r\n", PER_BOOT_BANNER); //APP_BANNER
	} else
		atm_print("%s _Read_AT_DataFlash() OK\r\n", PER_BOOT_BANNER); //APP_BANNER
	//show
	handle_at_show(NULL);
	#endif
}

/**
 * atcmd_savep(): Save setting values to Data Flash.
 * AT command: SAVEP
 */
void atcmd_savep(void)
{
	if (atcmd_savep_role_blocked()) {
		atcmd_tcpip_role_err8(at_type.role); //"Should not"
		return;
	}
	
	savep_operation();
	savep_debug();

	if (atcmd_savep_need_reset()) {
		atcmd_resp_rst(); //org.rst //atcmd_resp_cmd("Send 'RST' to reset MCU");
	} else {
		atcmd_ready();
	}
}

/**
 * atcmd_version(): print version information.
 * AT command: VERSION
 */
void atcmd_version(void)
{
	atcmd_resp_cmd(IPSPP_VERSION);	
}

#if 0
/*
 * atcmd_help(): Display Help Mesage.
 * AT command: HELP | -h | ?
 */
void atcmd_help(void)
{		
		sprintf(at_tmpstr, "RDY:           check entry AT Command mode");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "HELP | -h | ?  Show al AT Command Description");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "VERSION:       Display IPSPP version");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "RESTORE:       Restore default setup and wrrte to DataFlash");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "RST:           Reset MCU Module");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "SHOW:          Display current system information");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "SHOWP:         Display DataFlash information");
		atcmd_resp_cmd(at_tmpstr);	
		sprintf(at_tmpstr, "SAVEP:         Save parameters to Data Flash");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "BAUD:          setup _PRINT_UART/_PINS_UART baudrate, ex:baud 115200 8 0 1");
		atcmd_resp_cmd(at_tmpstr);
	
		sprintf(at_tmpstr, "ROLE <mode>    User option TCP/UDP mode");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "<mode> :0 : TCP server\r\n           1 : TCP dynamic Client");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "        2 : TCP static Client\r\n    3 : UDP server");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "        4 : UDP dynamic Client\r\n   5 : UDP static Client");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "usage : role 0");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "DHCPC ON/OFF:  DHCP client mode switch, ex:dhcpc on");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "MAC:           Host MAC address, ex:mac 00:60:6E:90:51");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "IP:            Host IP address, ex:ip 192.168.0.100");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "GW:            Host Getway address, ex:gw 192.168.0.1");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "MASK:          Host netmask address, ex:mask 255.255.255.0");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "TCPLPORT <Port num>                  TCP server port to listen on/connect");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "TCPDCONN <Remote IP>:<Remote Port>   TCP client dynamic connect to server");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "TCPSCONN <Remote IP>:<Remote Port>   TCP client static connect to server");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "UDPLPORT <Port num>                  UDP server port to listen on/connect");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "UDPDCONN <Remote IP>:<Remote Port>   UDP client dynamic connect to server");
		atcmd_resp_cmd(at_tmpstr);
		sprintf(at_tmpstr, "UDPSCONN <Remote IP>:<Remote Port>   UDP client static connect to server");
		atcmd_resp_cmd(at_tmpstr);
}
#endif //0

/**
 * atcmd_ready() : Response AT Command OK.
 * AT command: RDY
 */
//void atcmd_ready(void)
//{
//		char *okstr = "OK";
//		
//		atcmd_resp_cmd(okstr);
//}

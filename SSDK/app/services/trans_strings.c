/*******************************************
 * trans_level.c
 * Created 20240513 Joseph
 *
 *******************************************/
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

//#include <stdio.h>
//#include <string.h>
#include <stdarg.h>

#include "uip_arp.h"
#include "developer_conf.h"
#include "atcommand.h"
#include "dm9051.h"
#include "trans_level2.h"
#include "trans_strings.h"
#include "hal_system.h"

void command_ok(void);

const char *TRANSLEVEL_STR[] = {
	"System Boot...", //0
	"DHCPC Start...", //1
	"AT-CMD ready", //2
	"Trans Mode ready", //3
	"OK", //4
	"Send 'RST' to reset MCU", //5
	"[Note]", //6
	"Should", //7
	"Should not", //8
	"Wait an UDP client...", //"Trans-in ready", //9
	"To be", //10
	"DNSC Start...", //11
	"Bridge connection established...", //12
	"Wait TCP client...", //("Trans-in listen")("Listen Trans-in"), //13 
	"Host listen=", //14
//	"listen port=", //14
//	"UDP Listen Port=", //14
//	"TCP Listen Port=", //15
	"   (Sendto=)", //15
	" UDP_PRINT=", //16
	"(UDP_COMMAND=)", //17
	"UDP operation", //18
	"Rsrved", //"Role Command allow", //19
	"UDP Connection establish...", //20
	"(Pls hit enter, or ATCmd Data Dropped)", //"UART datain drop - no any connection...", //21
	"connect-to", //22
};

// Role mode strings (config and description)
const char *ROLEMODE_STR[] = {
    "TCPLPORT", "TCP_Server",
    "TCPDCONN", "TCP_Dynamic_Client",
    "TCPSCONN", "TCP_Static_Client",
    "UDPLPORT", "UDP_Server",
    "UDPDCONN", "UDP_Dynamic_Client",
    "UDPSCONN", "UDP_Static_Client"
};

const char *role_config_string(uint8_t role) {
    return ROLEMODE_STR[(role << 1) | 0];
}

const char *role_desc_string(uint8_t role) {
    return ROLEMODE_STR[(role << 1) | 1];
}

void print_clear_screen(void) {
//	_printf("\x1b[3J\x1b[2J\x1b[H");        // ANSI escape code to clear screen, clear scrollback buffer, and move cursor to home position
}

void atcmd_baseline(void)
{
		hook_u_writeuart2('\r');
		hook_u_writeuart2('\n');
}

/* 格式化字串「只送 udp printf、絕不落到 UART」的共用入口。
 *
 * 供其他模組（例如 etherbridge.c 的 trans-mode 除錯）取代各自手刻的
 * 「檢查 ready -> vsnprintf -> 逐字元丟 udp_printf_putchar()」小迴圈：
 * 該邏輯本就該由本模組統一持有，重複實作只會讓 buffer 大小、ready 判斷
 * 分散在多處、之後改一次要記得改兩次。
 *
 * 與 fputc() 的 UDP 路徑不同：這裡 not-ready 時直接
 * 整段捨棄（return 0），不會像 fputc 那樣退回 UART，因此可以安全用在
 * 「絕不能污染 UART 透明資料流」的熱路徑除錯。 */
int atm_printf_log(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    int n; //int i;

//    if (!udp_printf_is_ready()) {
//        return 0;
//    }

    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n <= 0) {
        return 0;
    }
    if (n > (int)sizeof(buf) - 1) {
        n = (int)sizeof(buf) - 1; /* 超長截斷，維持不越界 */
        /* 截斷會把格式字串尾端的換行一起砍掉。udp_printf_putchar() 只有
         * 收到 '\n' 才會 udp_printf_queue_line()，少了它這一整行會永遠
         * 卡在 udp_printf_line[] 不 enqueue（整行靜默消失），而且 line
         * buffer 停在滿載狀態，下一行的第一個字元會被溢位重置分支吃掉
         * ——實測就是 "[UART TX] ..." 少掉開頭 '[' 的現象。故補回換行。 */
        buf[n - 1] = '\n';
    }

	hal_uart_at_trans_write((const uint8_t *)buf, n);
    //for (i = 0; i < n; i++) {
    //    hook_u_writeuart2(buf[i]); //u_writeuart(), atp_uart_putc(buf[i]); //u_writeuart(buf[i]); //udp_printf_putchar((int)buf[i]);
    //}

    return n;
}

//void print_atm_setup(const char *head)
//{
//	atm_print("\r\n\r\n");
//	atm_print("%s\r\n", head);
//	atcmd_version();
//	//atm_print("+@ [%s][%s UART_CMD BAUD %lu]\r\n",
//	//	PROJECT_MCU_NAME, hal_uart_at_trans_get_name(), //as parse_usart_name(PINS_UART),
//	//	115200);
//	//atm_print("+@ [%s][serial] interfce\r\n", PROJECT_MCU_NAME);
//}

void print_resp_boot(void) {

	printf("POWER-ON - System...\r\n");
	
	//=print_atm_setup("");
	atm_print("\r\n\r\n[POWER-ON].system\r\n");
	atcmd_version();
	
	atcmd_baseline(); //diff to atcmd_resp_cmd("\r\n");
	atcmd_resp_cmd("$");
	atm_print("+$ [%s][%s AT_TRANS BORN BAUD %lu]\r\n",
		PROJECT_MCU_NAME, hal_uart_at_trans_get_name(), //as parse_usart_name(PINS_UART),
		115200);	//atcmd_version(); //handle_at_version("version\r");
	atcmd_resp_cmd("$");
	//atm_print("\r\n");
}

// [Test] Because SINCE AT COMMAND NOT WORKING 
//void print_resp_manual_dhcpc_mode(void) {
//	atcmd_baseline();
//	atcmd_resp_cmd(". " "$.");
//	atcmd_resp_cmd(". " IPSPP_MANUAL_TEST); //APP_BANNER
//	atcmd_resp_cmd(". " "$.");
//	atcmd_baseline();
//}

void atcmd_resp_pc_parameters(char *head)
{
//	atm_print("+UDP_CONTROLS:\r\n");
//	atcmd_comp_udp_print_port("UDP", _udp_print_config.ip_addr, _udp_print_config.rport);
//	atcmd_resp_cmd(at_tmpstr);
//	atcmd_comp_udp_command_port("UDP", _udp_command_chat.ip_addr, _udp_command_chat.lport);
//	atcmd_resp_cmd(at_tmpstr);
////	atm_print("+PC Ethernet:\r\n");
////	atm_print("+  -Protocol: UDP, PC's IP and listen port %u\r\n", at_type.udp_rport);
////	atm_print("+  -To IPSPP: %d.%d.%d.%d: %u\r\n",
////		at_type.hostip[0] & 0xff, at_type.hostip[0] >> 8, 
////		at_type.hostip[1] & 0xff, at_type.hostip[1] >> 8, at_type.u_lport);
//	atm_print("+UART_TARGET:\r\n");
//	atm_print("+  [Serial interface:] baudrate %lu\r\n", at_type.baudrate);
////	Use's partner PC:
////	local .1.66 listen port 2000
////			 remote: 1.23 port 52000
////	local.1.66 listen port 2000
////			remote: .1.23 port 7
////	local.1.66 listen port 1000
////			(only listen)
////	Serial port: COM8 115200

//	atm_print(" #NET-CTRL: UDP_PRINT= %d.%d.%d.%d:%d\r\n",
//		uip_ipaddr1(_udp_print_config.ip_addr), uip_ipaddr2(_udp_print_config.ip_addr), 
//		uip_ipaddr3(_udp_print_config.ip_addr), uip_ipaddr4(_udp_print_config.ip_addr),_udp_print_config.rport);
//	atm_print(" #NET-CTRL: (UDP_COMMAND=) %d.%d.%d.%d:%d\r\n",
//		uip_ipaddr1(_udp_command_chat.ip_addr), uip_ipaddr2(_udp_command_chat.ip_addr), 
//		uip_ipaddr3(_udp_command_chat.ip_addr), uip_ipaddr4(_udp_command_chat.ip_addr),_udp_command_chat.lport);

#if 0
	atm_print(" #UART-CTRL: [Serial interface:] baudrate %lu %s %s %s\r\n", at_type.baudrate,  
		SPRINT_WORDLEN_STR(USART_WordLength_8b), SPRINT_PARITY_STR(USART_Parity_No), SPRINT_STOP_STR(USART_StopBits_1));
#endif
}

static const char *padstr[] = {
	" ",   //if 3 digi
	"  ",  //if 2 digi
	"   ", //if 1 digi
};

void log_remote(char *head, uint8_t role, uip_ipaddr_t ip_raddr, uint16_t rport, uint16_t lport)
{
//	int len_ipaddr4 = sprintf(at_tmpstr, "%d", ip_raddr[1] >> 8);
//	udp_print(UDP_HEAD "%s Mode %s :Remote ip %d.%d.%d.%d%s:rport= %d, lport %u\r\n", head, role_config_string(role),
//						ip_raddr[0] & 0xff, ip_raddr[0] >> 8, 
//						ip_raddr[1] & 0xff, ip_raddr[1] >> 8, padstr[3 - len_ipaddr4],
//						rport, lport);
	udp_print(UDP_HEAD "%s remote server= %d.%d.%d.%d:%d\r\n", head,
						ip_raddr[0] & 0xff, ip_raddr[0] >> 8, 
						ip_raddr[1] & 0xff, ip_raddr[1] >> 8,
						rport);
	udp_print(UDP_HEAD "%s    (udp_bind=) %d.%d.%d.%d:%d\r\n", head,
						(uip_hostaddr[0] & 0xff), ((uip_hostaddr[0] >> 8)),
						(uip_hostaddr[1] & 0xff), ((uip_hostaddr[1] >> 8)),
						lport);
}

void log_configured(char *head, uint8_t role, uint16_t lport)
{
	uip_ipaddr_t ipaddr;
	int len_ipaddr4;

	uip_gethostaddr(ipaddr);
	len_ipaddr4 = sprintf(at_tmpstr, "%d", ipaddr[1] >> 8);
	udp_print(UDP_HEAD "%s Mode %s :Local ip  %d.%d.%d.%d%s\r\n", head, role_config_string(role), 
			uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
			uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr), padstr[3 - len_ipaddr4] /*, lport*/); //":port= %d"
}

void log_role_start(uint8_t role)
{
	udp_print(UDP_HEAD "%s Start...\r\n", role_config_string(role));
}

#ifdef TL_FLASH_NOT_WRITE_DBG
void display_flash_data(uint32_t addr, uint32_t data)
{
  //udp_print(".flash %x, %2u, %8x\r\n", addr, (addr - StartAddress) >> 2, data);
  atm_print(". [%s] flash %x, DW%02u, %8x\r\n", PROJECT_MCU_NAME, addr, (addr - StartAddress) >> 2, data);
}
void display_flash_data_Address2(uint32_t addr, uint32_t data)
{
  atm_print(". [%s] flash %x, DW%02u, %8x\r\n", PROJECT_MCU_NAME, addr, (addr - StartAddress2) >> 2, data);
}
#endif //TL_FLASH_NOT_WRITE_DBG

void display_str_end(char *head) {
	atm_print("//%s.end\r\n", head);
}

/* ------------------------------------------------------------- */
/* Static string‑related helper functions moved from trans_level.c */
/* ------------------------------------------------------------- */
//static 
void atcmd_resp_dhcpc(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[1]);
}

//static 
void atcmd_resp_dnsc(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[11]);
}

//static 
void print_resp_dnsc(void) {
    udp_print("%s\r\n", TRANSLEVEL_STR[11]);
}

//static 
void atcmd_resp_establish(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[12]); //"Bridge connection established..."
    udp_print("%s\r\n", TRANSLEVEL_STR[12]);
}

//static 
void atcmd_resp_tcpip_operation(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[18]);
}

//static 
void atcmd_resp_baud_operation(void) {
    sprintf(at_tmpstr, "UART Baud Rate= %d %d %d %s",
            at_show.baudrate, at_show.wordlen, at_show.parity,
            at_show.stop == 1 ? "1bit" :
            at_show.stop == 2 ? "2bit" : "xbit"); // AT UART
    atcmd_resp_cmd(at_tmpstr);
}

//static 
void atcmd_resp_atcmd_ready(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[2]); //+AT-CMD ready
}

//static 
void atcmd_resp_wait_client_ready1(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[9]); // 9 //"Wait an UDP client..."
}

void atcmd_resp_trans_ready1(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[3]); // 3 //"Trans Mode ready"
}

//void atcmd_resp_trans_ready(uint8_t id) {
//    atcmd_resp_cmd(TRANSLEVEL_STR[id]); // 3 or 9
//}

//static 
void atcmd_resp_trans_wait(uint8_t id) {
    atcmd_resp_cmd(TRANSLEVEL_STR[id]); // 3 or 13
}

//static 
void udp_print_trans_ready(void) {
    udp_print("%s\r\n", TRANSLEVEL_STR[3]);
}

//static 
void atcmd_ready(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[4]);
	command_ok();
}

//static 
void atcmd_resp_rst(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[5]); //"Send 'RST' to reset MCU",
}

//static 
void atcmd_resp_note(void) {
    atcmd_resp_cmd(TRANSLEVEL_STR[6]);
}

static void atcmd_resp_ip_line(const char *name, uip_ipaddr_t ipaddr)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "%s = %d.%d.%d.%d", name,
		uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
		uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
	atcmd_resp_cmd(at_tmpstr);
}

void atcmd_resp_mask(void)
{
	uip_ipaddr_t ipaddr;
	uip_getnetmask(ipaddr);
	atcmd_resp_ip_line("mask", ipaddr); /* at_type.hostmask */
}
void atcmd_resp_gw(void)
{
	uip_ipaddr_t ipaddr;
	uip_getdraddr(ipaddr);
	atcmd_resp_ip_line("gw", ipaddr); /* at_type.hostgw */
}
void atcmd_resp_ip(void)
{
	uip_ipaddr_t ipaddr;
	uip_gethostaddr(ipaddr);
	atcmd_resp_ip_line("ip", ipaddr); /* at_type.hostip */
}

void atm_resp_mac(uint8_t *macaddr)
{
//	snprintf(at_tmpstr, AT_TMPSTR_LEN, "MAC Address = %02X:%02X:%02X:%02X:%02X:%02X", eeprom_type.macaddr[0], eeprom_type.macaddr[1],
//						eeprom_type.macaddr[2], eeprom_type.macaddr[3], eeprom_type.macaddr[4], eeprom_type.macaddr[5]);
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "MAC Address = %02X:%02X:%02X:%02X:%02X:%02X", macaddr[0], macaddr[1],
						macaddr[2], macaddr[3], macaddr[4], macaddr[5]);
	atcmd_resp_cmd(at_tmpstr);
}

void atm_resp_par(void)
{
	uint8_t c_adr[6];
	memcpy(c_adr, &uip_ethaddr.addr[0], sizeof(uip_ethaddr.addr));
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "ETHADDR = %02X:%02X:%02X:%02X:%02X:%02X",
						c_adr[0],
						c_adr[1],
						c_adr[2],
						c_adr[3],
						c_adr[4],
						c_adr[5]);
	atcmd_resp_cmd(at_tmpstr);
	#if 1
	dm9051_get_mac(c_adr); //cspi_get_par(c_adr);
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "REG PAR = %02X:%02X:%02X:%02X:%02X:%02X",
						c_adr[0], //hal_bus_read_register(DM9051_PAR),
						c_adr[1], //hal_bus_read_register(DM9051_PAR+1),
						c_adr[2], //hal_bus_read_register(DM9051_PAR+2),
						c_adr[3], //hal_bus_read_register(DM9051_PAR+3),
						c_adr[4], //hal_bus_read_register(DM9051_PAR+4),
						c_adr[5]); //hal_bus_read_register(DM9051_PAR+5)
	atcmd_resp_cmd(at_tmpstr);
	#endif
}

/**
 * atcmd_tcpip_mac(): Setup MAC address.
 * AT command: MAC 00:60:6E:90:51:06
 */
void atcmd_tcpip_mac(uint8_t state)
{	
	//atm_resp_mac(uip_ethaddr.addr);
	if (state)
		atm_resp_mac(eeprom_show.macaddr); //flash "state", by showp
	else
		atm_resp_mac(uip_ethaddr.addr); //current, by "show", by set "mac"
	atm_resp_par();
}

/**
 * Display Baudrate Setup value
 * NOT AT command: Only subroutine
 */
//void atcmd_baud_msg(void)
//{
//		sprintf(at_tmpstr, "AT UART Baud Rate= %d %d %d %d", at_type.baudrate, at_type.wordlen ,at_type.parity, at_type.stop);
//		atcmd_resp_cmd(at_tmpstr);
//}

/**
 * atcmd_tcpip_dhcpc() : DHCP Client Enable/Disable.
 * AT command: DHCPC ON/OFF
 */
void atcmd_resp_dhcpc_mode(uint8_t sw)
{
		snprintf(at_tmpstr, AT_TMPSTR_LEN, "DHCP Mode= %d", sw);
		atcmd_resp_cmd(at_tmpstr);
}

void dhcp_net_set_mode(uint8_t sw)
{
		at_type.dhcpc_mode = sw;
}
//void atcmd_tcpip_dhcpc(uint8_t sw)
//{
//		at_type.dhcpc_mode = sw;
//		atcmd_resp_dhcpc_mode(sw);
//}

void display_role(uint8_t role)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "ROLE %d", role);
	/* HERE we can
	 *  strcat() to "ROLE" with "tcp Listen/tcp dconn/tcp sconn, udp Listen/udp dconn/udp sconn"
	 */
	atcmd_resp_cmd(at_tmpstr);
}


void display_keepalive(uint8_t sw)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive Mode= %u", sw);
	atcmd_resp_cmd(at_tmpstr);
}

void display_keepalive_no_data_period(uint8_t db)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive No_Data_Period= %u", db);
	atcmd_resp_cmd(at_tmpstr);
}
void display_keepalive_send_period(uint8_t db)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive Send_Period= %u", db);
	atcmd_resp_cmd(at_tmpstr);
}
void display_keepalive_send_count(uint8_t  db)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "Keepalive Send_Count= %u", db);
	atcmd_resp_cmd(at_tmpstr);
}

void display_baud_mode(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "Baud Rate= %d %d %d ", baudrate, wordlen, parity); //AT UART 
	switch(stop){	//at_show.stop
//			case 1:
//				strcat(at_tmpstr, "1bit(1)"); //mstop = UART_STOP_BIT_1;
//			break;
//			case 2:
//				strcat(at_tmpstr, "1.5bit(2)"); //mstop = UART_STOP_BIT_1_5; //1.5 bit
//			break;
//			case 3:
//				strcat(at_tmpstr, "2bit(3)"); //mstop = UART_STOP_BIT_2; //2 bit
//			break;
		case 1:
			strncat(at_tmpstr, "1bit", AT_TMPSTR_LEN - strlen(at_tmpstr) - 1); //mstop = UART_STOP_BIT_1;
		break;
		case 2:
			strncat(at_tmpstr, "2bit", AT_TMPSTR_LEN - strlen(at_tmpstr) - 1); //mstop = UART_STOP_BIT_1_5; //1.5 bit
		break;
	}
	atcmd_resp_cmd(at_tmpstr);
}

/**
 * atcmd_dns_srvpath() : DNS server path.
 * AT command: srvpath /~
 */
void atm_dns_srvpath(char *srvpath, int srvpath_len)
{
	char strbuf[36] = { 0 };
	memcpy(strbuf, srvpath, srvpath_len);
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "DNS Server Path = %s", strbuf);
	atcmd_resp_cmd(at_tmpstr);
}

void atm_resp_srvname(char *srvname, int srvname_len, char *portnum_str)
{
	char strbuf[36] = { 0 };
	memcpy(strbuf, srvname, srvname_len);
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "SrvName= %s%s", strbuf, portnum_str);
	atcmd_resp_cmd(at_tmpstr);
}

//static 
void atcmd_show_ip4_line(const char *key, uip_ipaddr_t ipaddr)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "%s= %d.%d.%d.%d", key,
		uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
		uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr));
	atcmd_resp_cmd(at_tmpstr);
}

//static 
void atcmd_show_conn_line(const char *key, uip_ipaddr_t ipaddr, uint16_t port)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "%s= %d.%d.%d.%d:%d", key,
		uip_ipaddr1(ipaddr), uip_ipaddr2(ipaddr),
		uip_ipaddr3(ipaddr), uip_ipaddr4(ipaddr),
		port);
	atcmd_resp_cmd(at_tmpstr);
}

uint8_t atcmd_show_dns_srvname(struct at_funcation *at_xxx)
{
		if (!at_xxx)
			return 0;

		if (at_xxx->dns_mode && at_xxx->dns_srvname_found) {
			snprintf(at_tmpstr, AT_TMPSTR_LEN, "DNS Found Name %s:%d", dhs_staus_msg, at_xxx->dns_srvport);
			atcmd_resp_cmd(at_tmpstr);
			return 1;
		}
		return 0;
}

void atcmd_resp_srvname(struct at_funcation *at_xxx, uint8_t sp) //(char *dn)
{
	char tmpbuf[8] = { 0 };

	if (!at_xxx)
		return;

	if (sp)
		snprintf(tmpbuf, sizeof(tmpbuf), ":%u", at_xxx->dns_srvport);
	
	atm_resp_srvname(at_xxx->dns_srvname, 32, tmpbuf);
}

//static 
void atcmd_show_dns_block(uint8_t state)
{
	snprintf(at_tmpstr, AT_TMPSTR_LEN, "DNS Server IP= %d.%d.%d.%d",
		uip_ipaddr1(at_show.dns_saddr), uip_ipaddr2(at_show.dns_saddr),
		uip_ipaddr3(at_show.dns_saddr), uip_ipaddr4(at_show.dns_saddr));
	atcmd_resp_cmd(at_tmpstr);

	if (state == 0) {
		//&& at_type.dns_mode && at_type.dns_srvname_found)
		if (!atcmd_show_dns_srvname(&at_show))
			atcmd_resp_srvname(&at_show, 1);
	} else {
//		sprintf(at_tmpstr, "DNS SrvName= %s", at_show.dns_srvname); //" : %d", at_show._dns_srvport
//		atcmd_resp_cmd(at_tmpstr);
		atcmd_resp_srvname(&at_show, 1);
	}
}

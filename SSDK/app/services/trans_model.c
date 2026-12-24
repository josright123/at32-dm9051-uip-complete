#include "developer_conf.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "atcommand.h"
#include "trans_show.h"
#include "trans_level.h"
#include "trans_level2.h"
#include "dataflash.h"
#include "dataflashdrv.h"
//void atcmd_print(const char *format, ...);
#include "hal_system.h"

extern struct uip_eth_addr uip_ethaddr;

extern uint32_t u32DataFlash[TL_TOTAL_COUNT]; //used[41 plus 1]

/* Read active data, J, Y
 */
static void atm_get_line(uint8_t i, uint32_t u32Data)
{
	switch(i) {
		case 0:
			break;
		case 1:
//			display_role_explore(data & 0x7);
//			atcmd_resp_dhcpc_mode_explore((data & 0x8) >> 3);
			at_show.role = (u32Data & 0x7);
			//if(u32Data & 0x8) {
			//	;
			//}else {
			//	;
			//}
			dhcp_net_set_mode(u32Data & 0x8 ? 1 : 0); //at_show.dhcpc_mode = 1; at_show.dhcpc_mode = 0;
			break;
		case 2:
//			atcmd_show_ip4_line_explore("ip", ipaddr);
			at_show.hostip[0] = (uint16_t)(u32Data);
			at_show.hostip[1] = (uint16_t)(u32Data >> 16);
			break;
		case 3:
//			atcmd_show_ip4_line_explore("mask", ipaddr);
			at_show.hostmask[0] = (uint16_t)(u32Data);
			at_show.hostmask[1] = (uint16_t)(u32Data >> 16);
			break;
		case 4:
//			atcmd_show_ip4_line_explore("gw", ipaddr);
			at_show.hostgw[0] = (uint16_t)(u32Data);
			at_show.hostgw[1] = (uint16_t)(u32Data >> 16);
			break;
		case 5: //DW ;5
//			atcmd_resp_listen_explore("tcp", data);
			at_show.t_lport = (uint32_t)(u32Data);
			break;
		case 6:
			//atcmd_show_conn_ip_explore("TCPSCONN", ipaddr);
			at_show.tcp_raddr[0] = (uint16_t)(u32Data);
			at_show.tcp_raddr[1] = (uint16_t)(u32Data >> 16);
			break;
		case 7:
//			atcmd_show_conn_ip_explore("TCPSCONN", ipaddr);
//			atcmd_show_conn_port_explore("TCPSCONN", data);
			at_show.tcp_rport = (uint32_t)u32Data;
			break;
		case 8: //DW ;8
//			atcmd_resp_listen_explore("udp", data);
			at_show.u_lport = (uint32_t)(u32Data);
			break;
		case 9:
			//atcmd_show_conn_ip_explore("UDPSCONN", ipaddr);
			at_show.udp_raddr[0] = (uint16_t)(u32Data);
			at_show.udp_raddr[1] = (uint16_t)(u32Data >> 16);	
			break;
		case 10:
//			atcmd_show_conn_ip_explore("UDPSCONN", ipaddr);
//			atcmd_show_conn_port_explore("UDPSCONN", data);
			at_show.udp_rport = (uint32_t)(u32Data);
			break;
		case 11:
//			atcmd_dnsc_mode_explore(data); //atcmd_resp_dns_mode_explore(data);
			at_show.dns_mode = (uint8_t)(u32Data);
			break;
		case 12:
//			atcmd_show_dns_block_explore(ipaddr);
			at_show.dns_saddr[0] = (uint16_t)(u32Data);
			at_show.dns_saddr[1] = (uint16_t)(u32Data >> 16);
			break;
		case 13:
//			atcmd_show_conn_port_explore("DNS_SRVPORT", data);
			at_show.dns_srvport = (uint32_t)(u32Data);
			break;
		case 14:
		case 15:
		case 16:
		case 17:
		case 18:
		case 19:
		case 20:
		case 21:
//			buf[28+0] = (uint8_t) data & 0xff;
//			buf[28+1] = (uint8_t) (data >> 8) & 0xff;
//			buf[28+2] = (uint8_t) (data >> 16) & 0xff;
//			buf[28+3] = (uint8_t) (data >> 24) & 0xff;
			//...
			at_show.dns_srvname[((i - 14) << 2) + 0] = (uint8_t)(u32Data);
			at_show.dns_srvname[((i - 14) << 2) + 1] = (uint8_t)(u32Data >> 8);
			at_show.dns_srvname[((i - 14) << 2) + 2] = (uint8_t)(u32Data >> 16);
			at_show.dns_srvname[((i - 14) << 2) + 3] = (uint8_t)(u32Data >> 24);
			//DNS Server Name char[32]
//			display_data_dnsname_explore(buf, 32);
			break;
		case 22:
		case 23:
		case 24:
		case 25:
		case 26:
		case 27:
		case 28:
		case 29:
//			buf[28+0] = (uint8_t) data & 0xff;
//			buf[28+1] = (uint8_t) (data >> 8) & 0xff;
//			buf[28+2] = (uint8_t) (data >> 16) & 0xff;
//			buf[28+3] = (uint8_t) (data >> 24) & 0xff;
//			display_data_srvpath_explore(buf, 32);
			at_show.dns_srvpath[((i - 22) << 2) + 0] = (uint8_t)(u32Data);
			at_show.dns_srvpath[((i - 22) << 2) + 1] = (uint8_t)(u32Data >> 8);
			at_show.dns_srvpath[((i - 22) << 2) + 2] = (uint8_t)(u32Data >> 16);
			at_show.dns_srvpath[((i - 22) << 2) + 3] = (uint8_t)(u32Data >> 24);
			break;
		
		case 30:
//			atcmd_show_conn_port_explore("DNS_SRVPORT", data);
			at_show.dns_srvport = (uint16_t)(u32Data);
			break;
		case 31:
			at_show.keepalive_mode = (uint8_t)(u32Data);
			at_show.keepalive_no_data_period = (uint8_t)(u32Data >> 8);
			at_show.keepalive_send_period = (uint8_t)(u32Data >> 16);
			at_show.keepalive_send_count = (uint8_t)(u32Data >> 24);
			break;
		case 32:
//			baudrate = data;
			at_show.baudrate = (uint32_t)(u32Data);
			break;
		case 33:
//			wordlen = (uint8_t)(data);
//			parity = (uint8_t)(data >> 8);
//			stop = (uint8_t)(data >> 16);
//			atcmd_resp_baud_mode_explore(baudrate, wordlen, parity, stop);
			at_show.wordlen = (uint8_t)(u32Data);
			at_show.parity = (uint8_t)(u32Data >> 8);
			at_show.stop = (uint8_t)(u32Data >> 16);
			break;
		case 34:
//			atm_translen_explore(trans_len);
//			atm_rst_count_explore(rst_count);
			at_show.trans_len = (uint16_t)(u32Data);
			at_show.rst_count = (uint16_t)(u32Data >> 16);
	#ifdef CUS_TEST
			if(showp_read_flag != 1) {
				at_show.rst_count = at_type.rst_count; //in xx case.
				at_show.rst_count++;
			}
	#endif //CUS_TEST
			break;
		case 35:
//			macaddr[0] = (uint8_t) (data >> 16);
//			macaddr[1] = (uint8_t) (data >> 24);
			eeprom_show.macaddr[0] = (uint8_t) (u32Data >> 16);
			eeprom_show.macaddr[1] = (uint8_t) (u32Data >> 24);
			break;
		case 36:
//			macaddr[2] = (uint8_t) (data);
//			macaddr[3] = (uint8_t) (data >> 8);
//			macaddr[4] = (uint8_t) (data >> 16);
//			macaddr[5] = (uint8_t) (data >> 24);
//			atm_resp_mac_explore(macaddr);
			eeprom_show.macaddr[2] = (uint8_t) (u32Data);
			eeprom_show.macaddr[3] = (uint8_t) (u32Data >> 8);
			eeprom_show.macaddr[4] = (uint8_t) (u32Data >> 16);
			eeprom_show.macaddr[5] = (uint8_t) (u32Data >> 24);
		
		#if 0
			atm_print("+ ------- Read Flash Mac ------- +\r\n");
			atm_print("+ ------- Due To ... Operate? ------- +\r\n");
			atm_print("+ %02x %02x %02x %02x %02x %02x\r\n",
				eeprom_show.macaddr[0], eeprom_show.macaddr[1], eeprom_show.macaddr[2],
				eeprom_show.macaddr[3], eeprom_show.macaddr[4], uip_ethaddr.addr[5]);
		#endif
			break;
		case 37:
//			atm_autoload_explore((uint16_t)data);
			eeprom_show.autoload = (uint16_t)(u32Data);
			break;
		case 38:
//			atm_vid_explore((uint16_t)data, (uint16_t)(data >> 16));
			eeprom_show.vid = (uint16_t)u32Data;
			eeprom_show.pid = (uint16_t)(u32Data >> 16);
			break;
		case 39:
//			atm_pincontrol_explore((uint16_t)data, (uint16_t)(data >> 16));
			eeprom_show.pincontrol = (uint16_t)u32Data;
			eeprom_show.wakeupcontrol2 = (uint16_t)(u32Data >> 16);
			break;
		case 40:
//			atm_control3_explore((uint16_t)data);
			eeprom_show.control3 = (uint16_t)u32Data;
			break;
	}
}

void unpack_buff_to_show(uint8_t activeDataFirst)
{
		//nonuse(start32Addr);
		//uint8_t offsetStart = 1; //(uint8_t)(start32Addr - StartAddress) >> 2;
	
		/* get data, already
		 */
		uint8_t i;
		uint8_t IndexDataFlash = 0;
		for(i = activeDataFirst; i < (activeDataFirst + TL_DATAFLASH_WORD_COUNT); i++) {
			atm_get_line(i, u32DataFlash[IndexDataFlash++]); //dhcpc_mode, Role...
		}

		//return start32Addr + (TL_DATAFLASH_WORD_COUNT << 2); //start32Addr + ((offset32Addr - offset32Addr_s) << 2);
}

#ifdef TL_FLASH_NOT_WRITE_DBG
//static 
void Display_AT_Params_J(uint8_t n)
{
	uint8_t i;
	atm_print(".rdFlash [LEGACY][Address1]\r\n");
//atm_print("Display_AT_Params_J count %u\r\n", n);
	for(i = 0; i < n ; i ++){
		if (!(i%8))
			atm_print("\r\n");
		display_flash_data((StartAddress + 4) + (i << 2), u32DataFlash[i + 1]);
	}
	atm_print("\r\n");
}

//static 
void Display_AT_Params_Y(uint8_t n)
{
	uint8_t i;
	uint32_t u32Addr;
	atm_print(".rdFlash [NEW][Address]");
	for(i = 0; i < n ; i ++){
		if (!(i%8))
			atm_print("\r\n");
		display_flash_data(StartAddress + (i << 2), u32DataFlash[i]);
	}
	atm_print("\r\n");
	atm_print(".rdFlash [NEW][Check]\r\n");
	u32Addr = StartAddress + (n * 4);
	display_flash_data(u32Addr, *((uint32_t *)u32Addr));
	display_flash_data(u32Addr + 4, *((uint32_t *)(u32Addr + 4)));
}

//void Display_AT_Params(void)
//{
//	if (model_sel) {
//atm_print("--- Display_AT_Params_J ---\r\n");
//		Display_AT_Params_J(TL_PAT_AND_DATA_COUNT);
//atm_print("--- Display_Page2_Param_J ---\r\n");
//		Display_Page2_Param_J(TL_PAGE2_WORD_COUNT);
//	} else {
//		Display_AT_Params_Y(TL_PAT_AND_DATA_COUNT);
//	}
//}
#endif

void atm_explore_line(struct at_funcation *at_temp, 
	struct eeprom_funcation *eeprom_temp, 
	uint8_t i, uint32_t data)
{
}

char hex_buf[38];
int atm_hex_line(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(hex_buf, sizeof(hex_buf), fmt, ap);
    va_end(ap);
    return n;
}

void explore_dword(struct at_funcation *at_temp, 
	struct eeprom_funcation *eeprom_temp, uint8_t i, uint8_t j)
{
	//atm_print(".explore %x, %2u, %8x", StartAddress + (i << 2), i, bufDataFlash[i]);
//	atm_print(".explore %x, %2u, %8x", StartAddress + (i << 2), i, u32DataFlash[i]);
//	atm_explore_line(at_temp, eeprom_temp, j, u32DataFlash[i]);
	//atm_explore_line(&at_temp, &eeprom_temp, i, bufDataFlash[i]);
	uint32_t data = u32DataFlash[i];
	char hex_line[38] = { ' ', };
	char blank_line[38] = { ' ', };
	char feed_line[4] = { '\r', '\n', 0, };
	int n = atm_hex_line(".explore %x, %2u, %8x", StartAddress + (i << 2), i, data);
	memset(hex_line, ' ', 38);
	memcpy(hex_line, hex_buf, n);
	memset(blank_line, ' ', 38);
	//atm_print(".explore %x, %2u, %8x", StartAddress + (i << 2), i, data);
	hex_line[36] = 0;
	blank_line[36] = 0;
	atm_printf_log(hex_line);
	switch(j) {
		case 0:
			break;
		case 1:
			//atm_printf_log(hex_line); 
			display_role_explore(data & 0x7);
			atm_printf_log(blank_line); atcmd_resp_dhcpc_mode_explore((data & 0x8) >> 3);
			break;
		case 2:
			at_temp->hostip[0] = (uint16_t)(data);
			at_temp->hostip[1] = (uint16_t)(data >> 16);
			//atm_printf_log(hex_line); 
			atcmd_show_ip4_line_explore("ip", at_temp->hostip);
			break;
		case 3:
			at_temp->hostmask[0] = (uint16_t)(data);
			at_temp->hostmask[1] = (uint16_t)(data >> 16);
			//atm_printf_log(hex_line); 
			atcmd_show_ip4_line_explore("mask", at_temp->hostmask);
			break;
		case 4:
			at_temp->hostgw[0] = (uint16_t)(data);
			at_temp->hostgw[1] = (uint16_t)(data >> 16);
			//atm_printf_log(hex_line); 
			atcmd_show_ip4_line_explore("gw", at_temp->hostgw);
			break;
		case 5: //DW ;5
			//atm_printf_log(hex_line); 
			atcmd_resp_listen_explore("tcp", data);
			break;
		case 6:
			at_temp->tcp_raddr[0] = (uint16_t)(data);
			at_temp->tcp_raddr[1] = (uint16_t)(data >> 16);
			atm_printf_log(feed_line);
			break;
		case 7:
			//atm_printf_log(hex_line); 
			atcmd_show_conn_ip_explore("TCPSCONN", at_temp->tcp_raddr);
			atm_printf_log(blank_line); atcmd_show_conn_port_explore("TCPSCONN", data);
			break;
		case 8: //DW ;8
			//atm_printf_log(hex_line); 
			atcmd_resp_listen_explore("udp", data);
			break;
		case 9:
			at_temp->udp_raddr[0] = (uint16_t)(data);
			at_temp->udp_raddr[1] = (uint16_t)(data >> 16);
			atm_printf_log(feed_line);
			break;
		case 10:
			//atm_printf_log(hex_line); 
			atcmd_show_conn_ip_explore("UDPSCONN", at_temp->udp_raddr);
			atm_printf_log(blank_line); atcmd_show_conn_port_explore("UDPSCONN", data);
			break;
		case 11:
			//atm_printf_log(hex_line); 
			atcmd_dnsc_mode_explore(data); //atcmd_resp_dns_mode_explore(data);
			break;
		case 12:
			at_temp->dns_saddr[0] = (uint16_t)(data);
			at_temp->dns_saddr[1] = (uint16_t)(data >> 16);
			//atm_printf_log(hex_line); 
			atcmd_show_dns_block_explore(at_temp->dns_saddr);
			break;
		case 13:
			//atm_printf_log(hex_line); 
			atcmd_show_conn_port_explore("DNS_SRVPORT", data);
			break;
		case 14:
			//memcpy(&buf[0], data, 4);
			at_temp->dns_srvname[0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 15:
			at_temp->dns_srvname[4+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[4+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[4+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[4+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 16:
			at_temp->dns_srvname[8+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[8+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[8+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[8+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 17:
			at_temp->dns_srvname[12+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[12+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[12+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[12+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 18:
			at_temp->dns_srvname[16+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[16+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[16+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[16+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 19:
			at_temp->dns_srvname[20+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[20+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[20+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[20+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 20:
			at_temp->dns_srvname[24+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[24+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[24+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[24+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 21:
			at_temp->dns_srvname[28+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvname[28+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvname[28+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvname[28+3] = (uint8_t) (data >> 24) & 0xff;
			//...
			//DNS Server Name char[32]
			//atm_printf_log(hex_line); 
			display_data_dnsname_explore(at_temp->dns_srvname, 32);
			break;
		case 22:
			//memcpy(&buf[0], data, 4);
			at_temp->dns_srvpath[0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 23:
			at_temp->dns_srvpath[4+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[4+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[4+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[4+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 24:
			at_temp->dns_srvpath[8+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[8+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[8+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[8+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 25:
			at_temp->dns_srvpath[12+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[12+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[12+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[12+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		
		case 26:
			at_temp->dns_srvpath[16+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[16+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[16+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[16+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 27:
			at_temp->dns_srvpath[20+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[20+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[20+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[20+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 28:
			at_temp->dns_srvpath[24+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[24+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[24+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[24+3] = (uint8_t) (data >> 24) & 0xff;
			atm_printf_log(feed_line);
			break;
		case 29:
			at_temp->dns_srvpath[28+0] = (uint8_t) data & 0xff;
			at_temp->dns_srvpath[28+1] = (uint8_t) (data >> 8) & 0xff;
			at_temp->dns_srvpath[28+2] = (uint8_t) (data >> 16) & 0xff;
			at_temp->dns_srvpath[28+3] = (uint8_t) (data >> 24) & 0xff;
			//atm_printf_log(hex_line); 
			display_data_srvpath_explore(at_temp->dns_srvpath, 32);
			break;
		
		case 30:
			//atm_printf_log(hex_line); 
			atcmd_show_conn_port_explore("DNS_SRVPORT", data);
			break;
		case 31:
			at_temp->keepalive_mode = (uint8_t)(data);
			at_temp->keepalive_no_data_period = (uint8_t)(data >> 8);
			at_temp->keepalive_send_period = (uint8_t)(data >> 16);
			at_temp->keepalive_send_count = (uint8_t)(data >> 24);
			//atm_printf_log(hex_line); 
			//display_keepalive_explore(
			//	at_temp->keepalive_mode,
			//	at_temp->keepalive_no_data_period,
			//	at_temp->keepalive_send_period,
			//	at_temp->keepalive_send_count);
			display_keepalive_mode_explore(at_temp->keepalive_mode);
			atm_printf_log(blank_line); display_keepalive_ndp_explore(at_temp->keepalive_no_data_period);
			atm_printf_log(blank_line); display_keepalive_sp_explore(at_temp->keepalive_send_period);
			atm_printf_log(blank_line); display_keepalive_sc_explore(at_temp->keepalive_send_count);
			break;
		case 32:
			at_temp->baudrate = data;
			atm_printf_log(feed_line);
			break;
		case 33:
			at_temp->wordlen = (uint8_t)(data);
			at_temp->parity = (uint8_t)(data >> 8);
			at_temp->stop = (uint8_t)(data >> 16);
			//atm_printf_log(hex_line); 
			atcmd_resp_baud_mode_explore(at_temp->baudrate, at_temp->wordlen, at_temp->parity, at_temp->stop);
			break;
		case 34:
			at_temp->trans_len = (uint16_t)(data);
			at_temp->rst_count = (uint16_t)(data >> 16);
			//atm_printf_log(hex_line); 
			atm_translen_explore(at_temp->trans_len);
			atm_printf_log(blank_line); atm_rst_count_explore(at_temp->rst_count);
			break;
		case 35:
			eeprom_temp->macaddr[0] = (uint8_t) (data >> 16);
			eeprom_temp->macaddr[1] = (uint8_t) (data >> 24);
			atm_printf_log(feed_line);
			break;
		case 36:
			eeprom_temp->macaddr[2] = (uint8_t) (data);
			eeprom_temp->macaddr[3] = (uint8_t) (data >> 8);
			eeprom_temp->macaddr[4] = (uint8_t) (data >> 16);
			eeprom_temp->macaddr[5] = (uint8_t) (data >> 24);
			//atm_printf_log(hex_line); 
			atm_resp_mac_explore(eeprom_temp->macaddr);
			break;
		case 37:
			//atm_printf_log(hex_line); 
			atm_autoload_explore((uint16_t)data);
			break;
		case 38:
			//atm_printf_log(hex_line); 
			atm_vid_explore((uint16_t)data);
			atm_printf_log(blank_line); atm_pid_explore((uint16_t)(data >> 16));
			break;
		case 39:
			//atm_printf_log(hex_line); 
			atm_pincontrol_explore((uint16_t)data, (uint16_t)(data >> 16));
			break;
		case 40:
			//atm_printf_log(hex_line); 
			atm_control3_explore((uint16_t)data);
			break;
	}
}

static uint16_t atm_explore_lines(uint8_t explore_flg)
{
	uint32_t *bufDataFlash = u32DataFlash;
	uint8_t i;
	do {
		struct at_funcation at_temp;
		struct eeprom_funcation eeprom_temp;
		if (get_dataflash_model()) { //= (model_sel) //#if DL_MODEL_MAKE == DL_MODEL_J2
			uint8_t n = TL_PAT_AND_DATA_COUNT; //((u32Addr- StartAddress) >> 2) + 1;
			atm_print("\r\n");
			atm_print("\r\n");
			atm_print("[FLASH_data]: %u\r\n", TL_TOTAL_COUNT);
			atm_print(".dumps rdFlash.Address [LEGACY]\r\n");

			for(i = 0; i < n ; i ++){
//				if (!(i%8)) atm_print("\r\n");
				if (explore_flg) {
					explore_dword(&at_temp, &eeprom_temp, i, i);
				} else
					atm_print(".explore %x, %2u, %8x\r\n", StartAddress + (i << 2), i, bufDataFlash[i]);
				//...
			}
			atm_print("\r\n");
			atm_print(".dumps rdFlash.Address2\r\n");
			//(.)
			atm_print(".explore %x, %2u, %8x\r\n", StartAddress2 + (0 << 2), 0, bufDataFlash[i]);
			
			//addr2
			atm_print("\r\n");
			atm_print(".rdFlash [LEGACY][Boot count]:\r\n");
			Show_AT_Page2_count_data();
			Show_AT_Page2_license_data();
			command_ok();
			return TL_TOTAL_COUNT;
		} else { //#elif DL_MODEL_MAKE == DL_MODEL_Y2
			uint8_t n = DATAFLASH_DATA_WORDS;
			atm_print("\r\n");
			atm_print("\r\n");
			atm_print("[FLASH_data]: %u\r\n", DATAFLASH_DATA_WORDS + 2);
			atm_print(".dumps rdFlash.Address [NEW]\r\n");

			for(i = 0; i < n ; i ++){
//				if (!(i%8)) atm_print("\r\n");
				if (explore_flg) {
					explore_dword(&at_temp, &eeprom_temp, i, i+1);
				} else
					atm_print(".explore %x, %2u, %8x\r\n", StartAddress + (i << 2), i, bufDataFlash[i]);
				//aaa
			}
			atm_print("\r\n");
			atm_print(".dumps rdFlash.Address.[check]\r\n");
			//(.)
			atm_print(".explore %x, %2u, %8x\r\n", StartAddress + (i << 2), i, bufDataFlash[i]);
			//(.)
			i++;
			atm_print(".explore %x, %2u, %8x\r\n", StartAddress + (i << 2), i, bufDataFlash[i]);
			
			//addr2
			atm_print("\r\n");
			atm_print(".rdFlash [NEW][Boot count]:\r\n");
			Show_AT_Page2_count_data();
			Show_AT_Page2_license_data();
			command_ok();
			return DATAFLASH_DATA_WORDS + 2;
		} //#endif
	} while(0);
}

//static ("dumps")
uint16_t show_at_active_data(void)
{
	return atm_explore_lines(0);
}

uint16_t explore_at_active_data(void)
{
	return atm_explore_lines(1);
}

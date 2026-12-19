/**
 **************************************************************************
 * @file     dm9051_diag_o.c
 * @brief    DM9051 Ethernet driver debug ops file
 **************************************************************************
 */
#include <stdint.h>
#include <stdio.h>
#include "developer_conf.h"
#include "dm9051_constants.h"
//#include "dm9051_internal.h"
#include "trans_level.h"

//#define atm_print atcmd_printf
#define udp_print printf //self declaration!!

#define DM_DEBUG_TYPE 0
#include "nosys/hex.h"

/**
 * @brief  Hex-dump received packet data for debug logging.
 *         Call dump_data(NULL, 0) to reset the internal log counter.
 */
#define MAX_RX_DUMP_DATA_LOG_ENTRIES  3000 //3 //1
static int dump_output_data(const uint8_t *packet_data, uint16_t packet_len)
{
    uint16_t i, j, rowsize = 32;
    uint16_t rlen;
	  atm_print("  ");
	  for (i = 0; i < packet_len; i += rlen) {
		  rlen = packet_len - i;
		  if (rlen >= rowsize) rlen = rowsize;
		  for (j = 0; j < rlen; j++) {
			  atm_print("%02x", packet_data[i + j]);
		  }
	  }
	  atm_print("\r\n");
	  return 1;
}
static int dump_data(const uint8_t *packet_data, uint16_t packet_len)
{
  static int link_log_reset_allow_num_dump_data = 0;

  if (!packet_data && !packet_len) {
    link_log_reset_allow_num_dump_data = 0;
    return 1;
  }

//  atm_print("dump %d, dumpMax %d\r\n", link_log_reset_allow_num_dump_data, MAX_RX_DUMP_DATA_LOG_ENTRIES);
  if (link_log_reset_allow_num_dump_data >= MAX_RX_DUMP_DATA_LOG_ENTRIES)
    return 0;

  {
    uint16_t i, j, rowsize = 32;
    int splen;
    uint16_t rlen;
    char line[120];

#if 1
	  //new
//	  atm_print("offset: %u\r\n", 0);
	  atm_print(" .");
#endif
    for (i = 0; i < packet_len; i += rlen) {
      rlen = packet_len - i;
      if (rlen >= rowsize) rlen = rowsize;

      splen = 0;
      splen += sprintf(line + splen, " %3u", i);
      for (j = 0; j < rlen; j++) {
        if (!(j % 8))  splen += sprintf(line + splen, " ");
        if (!(j % 16)) splen += sprintf(line + splen, " ");
        splen += sprintf(line + splen, " %02x", packet_data[i + j]);
      }
      udp_print("%s\r\n", line);
#if 1
	  //new
//	  atm_print("offset: %u\r\n", i);
//	  atm_print("  ");
      for (j = 0; j < rlen; j++) {
		  atm_print("%02x", packet_data[i + j]);
	  }
//	  atm_print("\r\n");
#endif
    }
#if 1
	  atm_print("\r\n");
#endif
  }
  link_log_reset_allow_num_dump_data++;
  return 1;
}

	static int link_log_reset_allow_num = 0;

	typedef enum {
	  DM_FALSE = 0,
	  DM_TRUE = !DM_FALSE,
	} enable_t;

	#if DM_ETH_DEBUG_MODE
	#if RX_LOG_DUMP_PAYLOAD_DATA
	static void room_printf_space(char *lineroom, int n)
	{
		int offset;
		for (offset = 0; offset < n; offset++)
			lineroom[offset] = ' ';
	}

	static void sprint_hex_dump0(int initspace, int titledn, char *prefix_str,
				   size_t tlen, int rowsize, const void *buf, 
				   int seg_start, size_t len, int cast_lf)
	{
	#if (drv_print) || (defined(__DM9051_AP_DEBUG_H) && ap_print)
	    #if 1
	    //[to be insteaded by 'dump_data(buf, len)']
	    char lineroombuff[MAX_HEX_LINE_BUF];
	    int print_linefeed_flag;
	    int si = seg_start;
	    int se = seg_start + len;
	    int titlec = 0;
	    int nspace = 0;
		int i;

	    for (i = si; i < se; i += rowsize) .....
	    {
		char linebuf[(12 * 3) + (3 * 16) + 1 + 32];
		int remaining = len - (i - si);
		int linelen = MIN(remaining, rowsize);
		const uint8_t *ptr = buf;
		int nb = 0;
		int j;

		nspace = room_printf_rxlen_head(lineroombuff, initspace);
		
		for (j = 0; j < linelen && (size_t)nb < sizeof(linebuf); j++)
		{
		    if (j && !(j % 8))
			nb += snprintf(linebuf + nb, sizeof(linebuf) - nb, " ");
		    if (((rowsize >> 1) != 8) && !(j % (rowsize >> 1)))
			nb += snprintf(linebuf + nb, sizeof(linebuf) - nb, " ");

		    nb += snprintf(linebuf + nb, sizeof(linebuf) - nb, "%02x ", *(ptr + i + j));
		}

		nspace += sprintf(lineroombuff + nspace, " ");
		if (prefix_str) {
		    nspace += sprintf(lineroombuff + nspace, "%s %.3x %s", prefix_str, i, linebuf);
		    while (titledn) {
			titledn--;
			prefix_str[titlec++] = ' ';
		    }
		} else {
		    nspace += sprintf(lineroombuff + nspace, "(dm9 xfer) %.3x %s", i, linebuf);
		}

		print_linefeed_flag = ((i + rowsize) < se) || cast_lf;
		udp_print("%s%s", lineroombuff, print_linefeed_flag ? "\r\n" : "");
	    }
	    
	    udp_print("___ + ___\r\n"); //MORE for compare!
	    #endif
	    dump_data(NULL, 0); //Reset counter
	    dump_data(buf, len); //Dump once
	#else
	    dump_data(buf, len); //Dump once
	#endif
	}
	#endif //RX_LOG_DUMP_PAYLOAD_DATA
	#endif //DM_ETH_DEBUG_MODE

	#if RX_LOG_DUMP_PACKET_NAME
	char *parse_buf_rx_packet(uint8_t *bff)
	{
	    if (bff[12] == 0x08 && bff[13] == 0x06)
		return "Arp";
	    else if (bff[23] == 0x11 && bff[34] == 0x00 && bff[35] == 0x43) //rx dhcp, src port 67
		return "Dhcp";
	    else if (bff[23] == 0x11 && bff[34] == 0x00 && bff[35] == 0x44) //tx dhcp, src port 68
		return "Dhcp";
	    else if (bff[23] == 0x01 && bff[34] == 0x08) 
		return "Icmp";
	    else
		return "Unknown_Others";
	}
	#endif

	static int sprint_headspace_dump0(size_t tlen, int also_print)
	{
		char lineroombuff[MAX_HEX_LINE_BUF];
	    char textspace[16];
	    int n = sprintf(textspace, "rxlen %4d", tlen);

	    room_printf_space(lineroombuff, n);
	    sprintf(lineroombuff + n, " %s", textspace);
		if (also_print)
			udp_print("%s\r\n", lineroombuff);

	    return n;
	}

	static void hex_limit_dump0(char *prefix_str, const void *buf, size_t tlen, size_t dlen) {
		int initspace = sprint_headspace_dump0(dlen, 0);
		sprint_hex_dump0(initspace, 0, prefix_str, tlen, MAX_HEX_SEGMENT,
			    buf, 0, LIMIT_LEN(tlen, dlen), DM_TRUE);
	}

	void dm_eth_output_hexdump(const void *buf, size_t len)
	{
		dump_output_data(buf, LIMIT_LEN(len, MIDL_HEADER_LENGTH)); //Dump directly
	}
	void dm_eth_input_hexdump(const void *buf, size_t len)
	{
	    if (!len)
		return;
//		atm_print("show %d, showMax %d\r\n", link_log_reset_allow_num, MAX_RX_LOG_ENTRIES);
	    if (link_log_reset_allow_num >= MAX_RX_LOG_ENTRIES) {
		return;
	    }
	#if RX_LOG_DUMP_PACKET_NAME
		do {
			char *pars = parse_buf_rx_packet((uint8_t *)buf);
			if (1)
			{
				const uint8_t *ip = (const uint8_t *)identified_tcpip_ip();
				if (!ip[0] & !ip[1] & !ip[2] & !ip[3]) {
					if (!strcmp(pars, "Arp"))
						udp_print("recv %s (tmp-on ip %d.%d.%d.%d)\r\n", pars, ip[0], ip[1], ip[2], ip[3]);
					else if (!strcmp(pars, "Dhcp") || !strcmp(pars, "Icmp"))
						udp_print("recv %s (tmp-on ip %d.%d.%d.%d)\r\n", pars, ip[0], ip[1], ip[2], ip[3]);
					else
						udp_print("recv (dumpRPkt %d / allowMax %d) rxlen %4d (tmp-on ip %d.%d.%d.%d)\r\n",
							link_log_reset_allow_num, MAX_RX_LOG_ENTRIES, len, ip[0], ip[1], ip[2], ip[3]);
					#if 1 //.temp
					hex_limit_dump0("(dm9 head   <<rx)", buf, len, MIDL_HEADER_LENGTH);
					#endif
					return;
				}

				if (!strcmp(pars, "Arp"))
					udp_print("recv %s\r\n", pars);
				else if (!strcmp(pars, "Dhcp") || !strcmp(pars, "Icmp"))
					udp_print("recv %s\r\n", pars);
				else
					udp_print("recv (dumpRPkt %d / allowMax %d) rxlen %4d\r\n",
						link_log_reset_allow_num, MAX_RX_LOG_ENTRIES, len);
			}
			#if RX_LOG_DUMP_PAYLOAD_DATA
			atm_print("[RAW-INFO] len=%u\r\n", len);
			hex_limit_dump0("(dm9 head   <<rx)", buf, len, MIDL_HEADER_LENGTH);
			#endif
		} while(0);
		link_log_reset_allow_num++;
	#endif
	}

static uint16_t capture_matched_count = 0;

int dm9006_capture_matches(const uint8_t *p, uint16_t n, uint16_t wire_len)
{
	capture_matched_count++;
	return 1;
}

void dm_reserve_input_head_and_time(uint8_t *headdata)
{
}

void dm_reserve_input_hexdump(uint8_t *buff, uint16_t rx_len)
{
}

uint16_t dm9006_capture_matched_count(void)
{
	return capture_matched_count;
}

void dm9006_capture_state_info(void)
{
}

uint32_t dm9006_current_duration(void)
{
	return hal_board_mstick(); // xx - capture_start;
}

void dm9006_tell_current_duration(void)
{
	//atm_print("[Stage][diag] duration link is up: %lu ms\r\n", dm9006_current_duration());
}

uint32_t dm9006_asked_current_duration(void)
{
	return dm9006_current_duration();
}

int dm9006_capture_poll(uint32_t now)
{
	return 0;
}

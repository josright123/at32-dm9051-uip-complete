#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "hal_system.h"
//#include "dm9051_port.h" //[TEMP]
//#define hal_print hal_drv_print //[TEMP]
#include "clock-arch.h"
//#include "developer_conf.h"
//#include "atcommand.h"
//#include "trans_level.h"


#define MIN(a, b)	((a < b) ? a : b)

#define APP_DM9006_RAW_CAPTURE //memo

/* Fixed, non-recycling capture: never retains pbufs or reads hardware twice.
 * UART export starts after the window closes; no packet-path hal_print. */
typedef struct {
    uint32_t ms;
    uint16_t len;
    uint8_t header[4];
    uint8_t data[1536];
} dm9006_capture_frame;

#define DM9006_TOTAL_COUNT	3U

static dm9006_capture_frame capture[DM9006_TOTAL_COUNT]; //[3U] //[4U];
static uint32_t capture_start, capture_seen, capture_full, capture_late;
static uint32_t capture_print_ms;
static unsigned int capture_state, capture_count, capture_frame, capture_offset;

#define DM9006_RSR_SRCP_MASK                        0x0CU        /* 0,RO; SRCP */
#define DM9006_RSR_SRCP_SHIFT                       2U

#define CAPTURED_TAKE_DURATION		0xffffff80	//8000U //600U //2500U	//5000U	//10000U	//20000U
//#define CAPTURED_START_SHOW			600U	//300U	//600U	//2500U	//5000U	//10000U	//20000U
#define CAPTURED_ROWSIZE_SHOW		56U		//48U	//32U

static uint32_t asked_current_duration = CAPTURED_TAKE_DURATION; //init

static uint16_t capture_matched_count = 0;

#if 1
int dm9006_capture_matches(const uint8_t *p, uint16_t n, uint16_t wire_len)
{
	if (n == 0)
		return 0;

	capture_matched_count++;
	return 1;
}

static uint8_t rsv_rx_header[4];
static uint32_t headnow;

//static 
static uint8_t *dm9006_capture_reserve(const uint8_t header[4], uint16_t len, uint32_t now)
{
    dm9006_capture_frame *f;
    if ( /* capture_state != 1U || */ /* <--- now not using capture window */ 
		header == NULL || len < 64U || len > 1536U) return NULL;
#if 0
    //if ((uint32_t)(now - capture_start) >= CAPTURED_TAKE_DURATION) { ++capture_late; return NULL; }
#endif
    ++capture_seen;
//hal_print("[ <Capture Seen = %lu <Capture Count = %lu ]\r\n", capture_seen, capture_count);
    if (capture_count == DM9006_TOTAL_COUNT || len > 1536U) { ++capture_full; return NULL; }
    f = &capture[capture_count++];
    f->ms = now; f->len = len;
    memcpy(f->header, header, 4);
    return f->data;
}

#if 1
void dm_reserve_input_head_and_time(uint8_t *headdata)
{
	uint32_t now = atp_mstick(); //hal_board_mstick();
	memcpy(rsv_rx_header, headdata, 4);
	headnow = now;
}

void dm_reserve_input_hexdump(uint8_t *buff, uint16_t rx_len)
{
  uint8_t *slot;
  /* update 'headnow' for later
  headnow = atp_mstick();
   */
  slot = dm9006_capture_reserve(rsv_rx_header, rx_len, headnow); //atp_mstick() //hal_board_mstick() //sys_now()
  if (slot == NULL) {
	//if (capture_full <= DM9006_TOTAL_COUNT) {
	//	hal_print("  capture_seen, NOT capture_count, capture_full, %lu %lu %lu\r\n", capture_seen, capture_count, capture_full);
	//}
    return;
  }
  hal_print("  capture_seen, capture_count, NOT capture_full, %lu %lu %lu\r\n", capture_seen, capture_count, capture_full);
  memcpy(slot, buff, rx_len);
}
#endif

uint16_t dm9006_capture_matched_count(void)
{
	return capture_matched_count;
}

static void dm9006_capture_state_info(void)
{
	hal_print("[RAW] frozen Rx-Seen=%lu Captured=%u full=%lu late=%lu\r\n",
		   (unsigned long)capture_seen, capture_count, (unsigned long)capture_full,
		   (unsigned long)capture_late);
}

static uint32_t dm9006_current_duration(void)
{
	//return hal_board_mstick() - capture_start;
	return atp_mstick() - capture_start;
}

void dm9006_tell_current_duration(void)
{
	hal_print("[Stage][diag] duration link is up: %lu ms\r\n", dm9006_current_duration());
}

uint32_t dm9006_asked_current_duration(void)
{
	asked_current_duration = dm9006_current_duration();
	
	//hal_print("[Stage][diag] Captured %lu / SPEC_TOTAL %lu\r\n", capture_count, DM9006_TOTAL_COUNT);
	//hal_print("[Stage][diag] duration ready state: %lu ms\r\n", asked_current_duration);
	
	return asked_current_duration;
}

/* ret: 0 normal, 1 stage-notice
 */
int dm9006_capture_poll(uint32_t now)
{
    dm9006_capture_frame *f;
    unsigned int i, n;
    if (capture_state == 0U) {
        capture_state = 1U; capture_start = now;
//hal_print("[RAW][state] 0 -> 1\r\n");
        //hal_print("[RAW] armed window=20000ms slots=4 filter=%s fcs=included\r\n",
        //       APP_DM9006_RAW_CAPTURE_FILTER == 1 ? "ICMP_ECHO_IPV4" : "ETH_88B5");
        return 0;
    }
    if (capture_state == 1U) {
		/* To state 2 that could show, immidiately after 50 ms with updated 'asked_current_duration'
		 */
//        if ((uint32_t)(now - capture_start) < 
//			MIN(asked_current_duration + 50, CAPTURED_TAKE_DURATION)) return;
        if ((uint32_t)(now - capture_start) < 
			MIN(asked_current_duration + 50, CAPTURED_TAKE_DURATION)) return 0;
//		hal_print("[Adopt][diag] duration ready late: %lu ms\r\n",
//			MIN(asked_current_duration + 50, CAPTURED_TAKE_DURATION));

        capture_state = 2U;
//		hal_print("[RAW][state] 1 -> 2\r\n");
        //hal_print("[RAW] frozen matched=%lu saved=%u full=%lu late=%lu\r\n",
        //       (unsigned long)capture_seen, capture_count, (unsigned long)capture_full,
        //       (unsigned long)capture_late);
		dm9006_capture_state_info();
    }
    //if (capture_state != 2U || (uint32_t)(now-capture_print_ms) < 10U) return;
    if (capture_state == 4U || (uint32_t)(now-capture_print_ms) < 10U) return 0;
    capture_print_ms = now;
    if (capture_frame == capture_count) {
		if (capture_state != 3U) {
			hal_print("-------------------\r\n");
			hal_print("[RAW][state] 2 -> 3\r\n");
			hal_print("[RAW] all frozen Rx-Seen=%lu Captured=%u full=%lu late=%lu finish printed!\r\n",
			   (unsigned long)capture_seen, capture_count, (unsigned long)capture_full,
			   (unsigned long)capture_late);
        	hal_print("[RAW] DONE; reset MCU to rearm; no/or continuous capture\r\n");
			hal_print("-------------------\r\n");
			//if (!is_license_avail(0))
			//	show_no_license();
        	capture_state = 3U;
			return 1;
		}
		return 0;
    }
    f = &capture[capture_frame];
    if (capture_offset == 0U)
        hal_print("[RAW-INFO] id=%u ms=%lu len=%u hdr=%02X%02X%02X%02X\r\n",
               capture_frame, (unsigned long)f->ms, f->len,
               //"src=%u ", (f->header[1] & DM9006_RSR_SRCP_MASK) >> DM9006_RSR_SRCP_SHIFT,
               f->header[0],f->header[1],f->header[2],f->header[3]);
    n = f->len - capture_offset; if (n > CAPTURED_ROWSIZE_SHOW) n = CAPTURED_ROWSIZE_SHOW;
    hal_print("[RAW-DATA] id=%u off=%u ", capture_frame, capture_offset);
    for (i=0; i<n; ++i) hal_print("%02X",f->data[capture_offset+i]);
    hal_print("\r\n");
    capture_offset += n;
    if (capture_offset == f->len) { ++capture_frame; capture_offset = 0U; }

	if (capture_frame == DM9006_TOTAL_COUNT) {
//		hal_print("[RAW][state] 3 -> 4\r\n");
		hal_print("[RAW] DONE; reset MCU to rearm; no more capture\r\n");
		//if (!is_license_avail(0))
		//	show_no_license();
		capture_state = 4U;
		return 1;
	}
	return 0;
}
#endif

#if 0
//	void dm_eth_output_hexdump(const void *buf, size_t len)
//	{
//		//empty //dump_output_data(buf, LIMIT_LEN(len, MIDL_HEADER_LENGTH)); //Dump directly
//	}
#endif
	void dm_eth_input_hexdump(const void *buf, size_t len)
	{
		//empty //hal_print("rx %lu:\r\n", len); //empty //
	}

#if 0
//#include "developer_conf.h"
//#include "dm9051_constants.h"
//#include "dm9051_internal.h"

//#define DM_PLAT_TYPE	0
//#include "plat.h"
//#define DM_DEBUG_TYPE 0
//#include "nosys/hex.h"

//static int dump_output_data(const uint8_t *packet_data, uint16_t packet_len)
//{
//    uint16_t i, j, rowsize = 32;
//    uint16_t rlen;
//	  hal_print("  ");
//	  for (i = 0; i < packet_len; i += rlen) {
//		  rlen = packet_len - i;
//		  if (rlen >= rowsize) rlen = rowsize;
//		  for (j = 0; j < rlen; j++) {
//			  hal_print("%02x", packet_data[i + j]);
//		  }
//	  }
//	  hal_print("\r\n");
//	  return 1;
//}

//	char *parse_buf_rx_packet(uint8_t *bff)
//	{
//	    if (bff[12] == 0x08 && bff[13] == 0x06)
//		return "Arp";
//	    else if (bff[23] == 0x11 && bff[34] == 0x00 && bff[35] == 0x43) //rx dhcp, src port 67
//		return "Dhcp";
//	    else if (bff[23] == 0x11 && bff[34] == 0x00 && bff[35] == 0x44) //tx dhcp, src port 68
//		return "Dhcp";
//	    else if (bff[23] == 0x01 && bff[34] == 0x08) 
//		return "Icmp";
//	    else
//		return "Unknown_Others";
//	}
//	
//static int link_log_reset_allow_num = 0;
//	void dm_eth_output_hexdump(const void *buf, size_t len)
//	{
//		dump_output_data(buf, LIMIT_LEN(len, MIDL_HEADER_LENGTH)); //Dump directly
//	}
//	void dm_eth_input_hexdump(const void *buf, size_t len)
//	{
//		do {
//			char *pars = parse_buf_rx_packet((uint8_t *)buf);
//			if (1)
//			{
//				const uint8_t *ip = (const uint8_t *)identified_tcpip_ip();
////				if (!ip[0] & !ip[1] & !ip[2] & !ip[3]) {
//					if (!strcmp(pars, "Arp"))
//						udp_print("recv %s (tmp-on ip %d.%d.%d.%d)\r\n", pars, ip[0], ip[1], ip[2], ip[3]);
//					else if (!strcmp(pars, "Dhcp") || !strcmp(pars, "Icmp"))
//						udp_print("recv %s (tmp-on ip %d.%d.%d.%d)\r\n", pars, ip[0], ip[1], ip[2], ip[3]);
//					else
//						udp_print("recv (dumpRPkt %d / allowMax %d) rxlen %4d (tmp-on ip %d.%d.%d.%d)\r\n",
//							link_log_reset_allow_num, MAX_RX_LOG_ENTRIES, len, ip[0], ip[1], ip[2], ip[3]);
//					#if 1 && 1 //.temp
//					if (!strcmp(pars, "Arp"))
//						hal_print("recv %s (tmp-on ip %d.%d.%d.%d)\r\n", pars, ip[0], ip[1], ip[2], ip[3]);
//					else if (!strcmp(pars, "Dhcp") || !strcmp(pars, "Icmp"))
//						hal_print("recv %s (tmp-on ip %d.%d.%d.%d)\r\n", pars, ip[0], ip[1], ip[2], ip[3]);
//					else
//						hal_print("recv (dumpRPkt %d / allowMax %d) rxlen %4d (tmp-on ip %d.%d.%d.%d)\r\n",
//							link_log_reset_allow_num, MAX_RX_LOG_ENTRIES, len, ip[0], ip[1], ip[2], ip[3]);
//					#else
//					hex_limit_dump0("(dm9 head   <<rx)", buf, len, MIDL_HEADER_LENGTH);
//					#endif
////					return;
////				}

////				if (!strcmp(pars, "Arp"))
////					udp_print("recv %s\r\n", pars);
////				else if (!strcmp(pars, "Dhcp") || !strcmp(pars, "Icmp"))
////					udp_print("recv %s\r\n", pars);
////				else
////					udp_print("recv (dumpRPkt %d / allowMax %d) rxlen %4d\r\n",
////						link_log_reset_allow_num, MAX_RX_LOG_ENTRIES, len);
//			}
//			#if RX_LOG_DUMP_PAYLOAD_DATA && 0
//			hex_limit_dump0("(dm9 head   <<rx)", buf, len, MIDL_HEADER_LENGTH);
//			#endif
//		} while(0);
//	}
#endif

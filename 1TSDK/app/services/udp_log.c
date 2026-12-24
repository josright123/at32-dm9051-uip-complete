#include <stdio.h>
#include <string.h>
#include "board_def.h"
#include "uip.h"
#include "uip_arp.h"
#include "uip_buf_access.h"
#include "developer_conf.h"
#include "trans_level.h"
#include "atcommand.h"
#include "udp_echo.h"
#include "udp_log.h"
#include "etherbridge.h"

//#define ADDR_NEW_MAP(p1,p2,p3,p4)		{HTONS((p1 << 8) | p2), HTONS((p3 << 8) | p4)}
//#define PRINT_ADDR	ADDR_NEW_MAP(255,255,255,0)
//#define PRINT_ADDR	IP_ADDR_MAP(255,255,255,0)
#define PRINT_ADDR	IP_ADDR_MAP(255,255,255,255)

#define UDP_PRINT_L_PORT	    2525
//#define UDP_PRINT_REMOTE_PORT	1000
#define UDP_PRINT_REMOTE_PORT	3000

#if UDP_LOG_EN
/* main_control.c
 */
const EtherBridge_t udp_print_config = {
	PRINT_ADDR,
	UDP_PRINT_L_PORT, //2525
	UDP_PRINT_REMOTE_PORT //1000
};
#endif

#if UDP_LOG_EN
#define UDP_LOG_BUF_SIZE 2048 //512 //x 250 //256 //2048

static char udp_log_buf[UDP_LOG_BUF_SIZE]; //2048, 512...
 // [128][2*128] Not enough: 312 bytes happen in booting, [UDP_LOG_BUF_SIZE] 512 for larger,
 //NOT "char send_udp_print_buf[UDP_LOG_BUF_SIZE];"
char send_udp_print_buf[SEND_UDP_PRINT_EXTEND_SIZE]; //[1000]; Copied in from 'udp_log_buf[]' //Start from len= 0, so NO need as 2048 (BOUNDARY LARGE QUANTITY)
static volatile int udp_log_head = 0;
static volatile int udp_log_tail = 0;

struct uip_udp_conn *log_udp_conn = NULL;

void udp_log_putc(char c)
{
    int next_head;
    if (log_udp_conn == NULL) return;

    next_head = (udp_log_head + 1) % UDP_LOG_BUF_SIZE;
    if (next_head != udp_log_tail) {
        udp_log_buf[udp_log_head] = c;
        udp_log_head = next_head;
    }
}

//void udp_log_putc_result(void)
//{
//    if (log_udp_conn == NULL) {
//		atm_print("udp_print but (log_udp_conn == NULL)\r\n");
//		return;
//	}
//	atm_print("udp_print, then udp_log_tail %d udp_log_head %d\r\n", udp_log_tail, udp_log_head);
//}

void udp_log_init_r0(void)
{
	if (log_udp_conn)
		return;
	log_udp_conn = udp_client_type(&udp_print_config);
	if (log_udp_conn) {
		log_udp_conn->appstate.udp_conn_name = udp_udpconn_name[0]; //"udp_print_establish";
		log_udp_conn->appstate.udpapp.bridge.to_show_udp_new = 0; //keep 0
		rotate_random_and_show(udp_udpconn_name[0]);
	}
	if (log_udp_conn) {
		//.udp_print("[ATCMD LOG] READY %s\r\n", head);
		uip_udp_periodic_conn(log_udp_conn); //GO to udp_log_appcall(), has uip_send() insided
		
		if (uip_len > 0) {
			uip_arp_out();
			ethernetif_output();
		}
	}
}

//struct uip_udp_conn *udp_log_init(const EtherBridge_t *config)
//{
//    struct uip_udp_conn *conn;
//	conn = udp_client_type(config);
//	if (conn) {
//		conn->appstate.udp_conn_name = udp_udpconn_name[0]; //"udp_print_establish";
//		conn->appstate.udpapp.bridge.to_show_udp_new = 0; //keep 0
//		rotate_random_and_show(udp_udpconn_name[0]);
//	}
//	if (conn) {
//		//.udp_print("[ATCMD LOG] READY %s\r\n", head);
//		uip_udp_periodic_conn(conn); //GO to udp_log_appcall(), has uip_send() insided
//		
//		if (uip_len > 0) {
//			uip_arp_out();
//			ethernetif_output();
//		}
//	}
//    return conn;
//}

void net_show_udp_log(void)
{
	net_ctrl_udp_connect(log_udp_conn);
}

void at_command_handler(char *tmpstr);

char *g_atcmd_ptr;
char g_atcmd_report_buf[SEND_UDP_RESP_COMMAND_SIZE];

char *g_atcmd_udp_reply_ptr = NULL;
int g_atcmd_udp_reply_len = 0;
int g_atcmd_udp_reply_len_want = 0;

//extern char *g_atcmd_ptr;
//extern char g_atcmd_report_buf[SEND_UDP_RESP_COMMAND_SIZE]; //[256];

//extern char *g_atcmd_udp_reply_ptr;
//extern int g_atcmd_udp_reply_len;

uint8_t on_udp_print(char uartchar)
{
	if (g_atcmd_udp_reply_ptr != NULL) {
		if (g_atcmd_udp_reply_len < (int)sizeof(g_atcmd_report_buf)) { //NOT 1400
			g_atcmd_udp_reply_ptr[g_atcmd_udp_reply_len++] = uartchar;
		}
		g_atcmd_udp_reply_len_want++;
		return 1; //yes
	}
	return 0; //no
}

uint8_t on_udp_buf_print(const uint8_t *src, uint16_t len)
{
	uint16_t index;

	//= _on_udp_print((char)src[index]); x n
	if (g_atcmd_udp_reply_ptr != NULL) {
		for (index = 0; index < len; index++) {
			if (g_atcmd_udp_reply_len < (int)sizeof(g_atcmd_report_buf)) { //NOT 1400
				g_atcmd_udp_reply_ptr[g_atcmd_udp_reply_len++] = (char)src[index];
			}
			g_atcmd_udp_reply_len_want++;			
		}
		return 1; //yes
	}
	return 0; //no
}

void udp_log_send(void)
{
    int dedicated_head_start = udp_log_head;
    int dedicated_tail_start = udp_log_tail;
    int instead_tail = udp_log_tail;
    
    int dedicated_len = 0; 
    int dedicated_tail = 0;
    int statistic_line = 0;
	
	static int total_line = 0;
    
    static int len = 0;
		int calc_diff;

				//Keep buffer small enough to not exceed uip_mss or stack limits
        calc_diff = len;
				while (instead_tail != dedicated_head_start && len < sizeof(send_udp_print_buf)) { //'instead_tail'
					send_udp_print_buf[len++] = udp_log_buf[instead_tail]; //'instead_tail'
					instead_tail = (instead_tail + 1) % UDP_LOG_BUF_SIZE; //'instead_tail','instead_tail'
			
					//[JJ.ADD]
					if (send_udp_print_buf[len-1] == '\r' || send_udp_print_buf[len-1] == '\n') {
						
						dedicated_len = len;
						dedicated_tail = instead_tail; //'instead_tail'
						statistic_line++;
						//atcmd_printf("c[%d] %02x,+line%d,", len-1, send_udp_print_buf[len-1], statistic_line);
						
						if ((len >= 2) && (send_udp_print_buf[len - 2] == '\r' || send_udp_print_buf[len - 2] == '\n')) {
							statistic_line--;
							//atcmd_printf("-line%d,", statistic_line);
						}
					}
				}
				calc_diff = len - calc_diff;

        if (dedicated_len > 0) {
					udp_log_tail = dedicated_tail; //dedicated_tail;
					total_line += statistic_line;
				}

        if (dedicated_len > 0) {
//					atm_print("       --- udp_log_appcall ... uip_flag %x/ section len %d--- total len %d // %d BL\r\n",
//										uip_flags, calc_diff, len, statistic_line);
					if (g_net_state == NET_STATE_READY) { //"if (1)"
						int i = 0, index = 0;

//						atm_print("       --- udp_log_send() uip_flag %x (send_len %d)\r\n",
//										uip_flags, dedicated_len); //"// %d BL %d TL total_len %d", statistic_line, total_line, len
						if (dedicated_len < sizeof(send_udp_print_buf))
							send_udp_print_buf[dedicated_len] = 0; // NOT essential ??
						//atm_print("%s (total len %d)\r\n", send_udp_print_buf, dedicated_len);

						//#if 1 //post-make 
						/* add_T_TL() */
						//dedicated_len += sprintf(&send_udp_print_buf[dedicated_len], 
						//		" // %d L %d TL\n", statistic_line, total_line);
						//#endif	
						atm_print("(udp_print total len %d)\r\n", dedicated_len);
						uip_send(send_udp_print_buf, dedicated_len); //eth.udp.done, uip_udp_send
									
						#if 1 //?
							while (index < dedicated_len &&
							       (send_udp_print_buf[index] == '\r' || send_udp_print_buf[index] == '\n'))
								index++;
							for (i = 0; i < 5; i++) {
								if ((index+i) >= dedicated_len && (index+i) < sizeof(send_udp_print_buf))
									send_udp_print_buf[index+i] = ' ';
							}
						#endif
						len = 0;
					}
        }
}

void udp_log_appcall(void)
{
		#if 1
		if (uip_newdata()) {
			if (log_udp_conn) {
				uint16_t ht_srcport, ht_destport;

				ht_srcport = HTONS(UDPBUF->srcport);
				ht_destport = HTONS(UDPBUF->destport);

				udp_printf("udp_ newdata, dstPort %u srcPort %u\r\n", ht_destport, ht_srcport);
				if (ht_destport == udp_print_config.lport || 
					ht_srcport == udp_print_config.rport) //~(ht_destport == 51000 || ht_srcport == 1000)
				{
					udp_printf("udp_ newdata, udp_print, len %d\r\n", uip_len);
				}
//				else if (ht_destport == 7)
//				{
//					// uip_udp_conn->rport = UDPBUF->srcport; /* REMOVED: This will break the generic listener which is relate to the uip.c fix! */
//					udp_printf("udp_ newdata, echo_print, len %d\r\n", uip_len);
//				}
//				if (ht_destport == 7)
//				{
//					check_udp_conn("chk-on-echo_udp");
//				}
			}
		}
		#endif
		#if 1
		if (uip_newdata()) {
			//uint8_t ret;
			//char *tmpstr;
		
			/* Ensure null termination for string parsing */
			if (uip_datalen() < UIP_APPDATA_SIZE) {
				((char *)uip_appdata)[uip_datalen()] = '\0';
			} else {
				((char *)uip_appdata)[UIP_APPDATA_SIZE - 1] = '\0';
			}

			g_atcmd_ptr = strtok((char *)uip_appdata, " \r\n");
			#if 1
			//Change to-use: _g_atcmd_udp_reply_ptr, g_atcmd_udp_reply_len, ...
			g_atcmd_udp_reply_ptr = g_atcmd_report_buf; //(char *)uip_appdata;
			g_atcmd_udp_reply_len = 0;
			#endif
			if (g_atcmd_ptr != NULL) {
				at_command_handler(g_atcmd_ptr);
				#if 1
				if (g_atcmd_udp_reply_len > 0) {
					uip_send((char *)g_atcmd_udp_reply_ptr, g_atcmd_udp_reply_len); //uip_udp_send(g_atcmd_udp_reply_len);
				}
				g_atcmd_udp_reply_ptr = NULL;
				#endif
				return;
			}
			g_atcmd_udp_reply_ptr = NULL;
#if 0
			tmpstr = strtok((char *)uip_appdata, " \r\n");
			if (tmpstr != NULL) {
				_g_atcmd_udp_reply_ptr = (char *)uip_appdata;
				g_atcmd_udp_reply_len = 0;
			
				//Can pre-use: _g_atcmd_udp_reply_ptr, g_atcmd_udp_reply_len, ...
				
				ret = at_process_command_string(tmpstr); //_util_process_command_string(tmpstr);
				
				if (g_atcmd_udp_reply_len > 0) {
					uip_udp_send(g_atcmd_udp_reply_len);
				}
				_g_atcmd_udp_reply_ptr = NULL;
				return;
			}
#endif
		}
		#endif

        if (uip_poll()) { //UIP_UDP_TIMER
			udp_log_send();
        }
}

#endif /* UDP_LOG_EN */

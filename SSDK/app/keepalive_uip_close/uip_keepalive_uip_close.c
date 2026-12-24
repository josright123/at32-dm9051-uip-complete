//uip_keepalive_uip_close.c
#include "string.h"
#include "uip_arp.h"
#include "developer_conf.h"
#include "atcommand.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "uip_keepalive.h"
#include "uip_keepalive_uip_close.h"
#include "keepalive_state.h"
#include "hal_system.h"

struct timer dbgka_tm;
struct timer client_tm;

void handle_keepalive_close_pending(uint8_t c)
{
	struct uip_conn *conn = &uip_conns[c];
	struct bridge_conn_state *ka = &conn->appstate.bridge;
	//uint8_t c = (uint8_t)(conn - uip_conns); // compute connection index safely (UIP_CONNS <= 255)
	//atm_print("handle_keepalive_close_pending() check c %u (%u ~ %u)\r\n",
	//	c, 0, UIP_CONNS);
//	if (c >= UIP_CONNS) {
//		// Invalid connection index, abort processing
//		return;
//	}

	if (!ka->newdata_cp) {
//		if (close_state[c] == CLOSE_DONE) {
//			return;
//		}
		return;
	}

	if (uip_aborted() || uip_closed())
		atm_print("HERE uip_keepalive_poll() %s\r\n",
			uip_aborted() ? "UIP_ABORT" : uip_closed() ? "UIP_CLOSE" : "UIP_XXXXX");

	uip_poll_conn(conn); /* 觸發 appcall 斷線分支（送 FIN 或 RST） */
	if (uip_len > 0) {
		uip_arp_out();
		tapdev_send();
	}	
	/* 若 uip_rexmit() 時 appcall 會直接 return，使 _close_pending 保留未清，
	 * 則不清空 _newdata_cp，讓該 conn 在下一輪 keepalive poll 時
	 * 繼續嘗試發送斷線封包 */
	#if CLOSE_STATE_STUDY
	if (ka->close_pending == BRIDGE_CLOSE_NONE)
		atm_print("handle_keepalive_close_pending() (original procedure to BRIDGE_CLOSE_NONE)\r\n");
	#endif
	if (ka->close_pending == BRIDGE_CLOSE_FIN) {
		if (conn->tcpstateflags == UIP_LAST_ACK || conn->tcpstateflags == UIP_FIN_WAIT_1 || 
		    conn->tcpstateflags == UIP_FIN_WAIT_2 || conn->tcpstateflags == UIP_CLOSING || 
		    conn->tcpstateflags == UIP_TIME_WAIT || conn->tcpstateflags == UIP_CLOSED) {
//			ka->close_pending = BRIDGE_CLOSE_NONE;
//			close_state[c] = CLOSE_DONE;
			atm_print("handle_keepalive_close_pending() (early BRIDGE_CLOSE_FIN to BRIDGE_CLOSE_NONE)\r\n");
		}
	} else if (ka->close_pending == BRIDGE_CLOSE_RST) {
		if (conn->tcpstateflags == UIP_CLOSED) {
//			ka->close_pending = BRIDGE_CLOSE_NONE;
//			close_state[c] = CLOSE_DONE;
			atm_print("handle_keepalive_close_pending() (early BRIDGE_CLOSE_RST to BRIDGE_CLOSE_NONE)\r\n");
		}
	}

	if (ka->close_pending == BRIDGE_CLOSE_NONE) {
		ka->newdata_cp = BRIDGE_CLOSE_NONE;
		#if CLOSE_STATE_STUDY
		close_state[c] = CLOSE_IDLE; //MUST DO FOR re-cycle using..
		#endif
	}
}

uint8_t tcp_connect_reconnect = FALSE; //uint8_t tcp_current_reconnect = FALSE;

uint8_t uip_close_pending_poll(void)
{
	uint8_t c;
	uint8_t has_close_pending = 0;

	if (!tcp_connected) {
		if (at_type.role == ROLE_TCP_SERVER) {
			if (tcp_connected_closed) {
				uint8_t tcpc = get_tcp_conn();
				if (tcpc == 0) {
					atcmd_resp_cmd("all closed");
					EthernetInit_Done(); //Added, 20260630 JJ (TCP SERVER RE-START) //EthernetInit_Done_ready_prompt("Re-Enter-role0");
					tcp_connected_closed = FALSE; //of ROLE_TCP_SERVER
				}
				else {
					if (timer_expired(&dbgka_tm)) {
						timer_reset(&dbgka_tm);
						#if UIP_CLOSE_DEBUG || 1
						atm_print("[DISC] waiting close, tcp_conns=%u\r\n", tcpc);
						#endif
					}
				}
			}
		}
		else if (at_type.role == ROLE_TCP_DCLIENT || at_type.role == ROLE_TCP_SCLIENT) {
			if (tcp_connect_reconnect) {
				//=reach_timer_tcp_reconnect()				
				if (timer_expired(&client_tm)) {
					//...
					char *head = "pending_poll";
					atm_print(" #---------------- %s, timer_reset %d ms ---\r\n", head, client_tm.interval);
					timer_reset(&client_tm); //timer_restart(&client_tm);
					//atm_print("[DISC].3 #-------- role %u; client checking close, tcp_conns=%u ---\r\n", at_type.role, get_tcp_conn());
					EthernetInit_Done(); //Added, 20260917 JJ  (TCP CLIENT RE-START)
					//tcp_connect_reconnect = FALSE; //AS WELL as ROLE_TCP_SERVER
//	atm_print("Stop\r\n");
//	while(1) ;
				}
			}
		}
		return 0;
	}
	
	tcp_connect_reconnect = FALSE; //AS WELL as ROLE_TCP_SERVER

	for (c = 0; c < UIP_CONNS; c++) {
		struct uip_conn *conn = &uip_conns[c];
		if (
		#if CLOSE_STATE_STUDY
			close_state[c] != CLOSE_IDLE || 
		#endif
			conn->appstate.bridge.newdata_cp) {
			
		#if CLOSE_STATE_STUDY
			if (close_state[c] != CLOSE_IDLE)
				atm_print("handle pending.A (ka->close_pending != BRIDGE_CLOSE_NONE) so close_state[c] is 'CLOSE_WAIT_ACK'\r\n");
			if (conn->appstate.bridge.newdata_cp)
				atm_print("handle pending.B (kconn->appstate.bridge.newdata_cp) so here is 'newdata_cp'\r\n");
		#endif
			
			has_close_pending = 1;
			handle_keepalive_close_pending(c);
		}
		
		#if CLOSE_STATE_STUDY
		if (close_state[c] == CLOSE_IDLE) {
//			atm_print("(ka->close_pending == BRIDGE_CLOSE_NONE) so here close_state[c] is CLOSE_IDLE\r\n");
		}
		#endif
	}
	
	if (has_close_pending) {
		if (get_tcp_close_pending_conn() == 0) {
			tcp_connected_closed = TRUE;
			
			//atm_print("tcp_connected_closed = TRUE, get_tcp_close_pending_conn() == 0\r\n");
			quit_page(); //tcp client
			
			#if UIP_CLOSE_DEBUG
			atm_print("HERE uip_keepalive_poll() -- tcp_connected_closed = TRUE -----------------\r\n");
			#endif
			timer_set(&dbgka_tm, 1000);
		}
		return 1;
	}

	return 0;
}

void set_timer_tcp_reconnect(char *head)
{
	#define RECONN_TIME_MS	30000 //15000
	atm_print(" #---------------- %s, timer_set %d ms ---\r\n", head, RECONN_TIME_MS);
	timer_set(&client_tm, RECONN_TIME_MS); //15000, 3000, 30000
//	timer_restart(&client_tm); //timer_reset(&client_tm); //timer_set(&client_tm, 30000);
//	atm_print("[DISC].1 #-------- role %u; client connections closed, tcp_conns=%u ---\r\n", at_type.role, get_tcp_conn());
//	atm_print("[DISC].2 #-------- role %u; client connections closed, tcp_conns=%u ---\r\n", at_type.role, get_tcp_conn());
	tcp_connect_reconnect = TRUE;
}

//void reach_timer_tcp_reconnect(void)
//{
//}

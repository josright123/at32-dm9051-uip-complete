/* Keepalive core 
 */
#include "uip_arp.h"
#include "developer_conf.h"
#include "atcommand.h"
#include "etherbridge.h"
#include "trans_level.h"
#include "uip_keepalive.h"
#include "uip_keepalive_uip_close.h"
#include "keepalive_state.h"
#include "hal_system.h"

#if CLOSE_STATE_STUDY
keepalive_close_state_t close_state[UIP_CONNS];
#endif

void keepalive_init(void)
{
}

void ka_spinner_show(void)
{
#if NETPORT_VER_DATA_MODE_LOG || U2ETH_TEMP_DATA_MODE_LOG
	static struct timer spin_tm = {
		0,
		800, //1200,
	};
	if (timer_expired(&spin_tm)) {
		timer_reset(&spin_tm);
		static const char spinner[] = "-\\|/";
		static uint8_t spin_tx = 0;
		atm_print("\b%c", spinner[spin_tx++ % 4]);
	}
#endif
}

void request_bridge_fin_ack(uint8_t c)
{
	//set_bridge_close_pending_for_conn(c, close_mode);
	uip_conns[c].appstate.bridge.close_pending = BRIDGE_CLOSE_FIN;
	uip_conns[c].appstate.bridge.newdata_cp = BRIDGE_CLOSE_FIN;
	#if CLOSE_STATE_STUDY
	close_state[c] = CLOSE_WAIT_ACK;
	#endif
}

#if 1
#if 1
static void uip_keepalive_conn_reset_activity(struct uip_conn *conn)
{
	conn->appstate.bridge.ka_probe_cnt = 0;
	conn->appstate.bridge.ka_last_rx_ms = clock_time();
	conn->appstate.bridge.ka_probe_ms = 0;

	/* 暫測: 防呆：period/count 為 0（未設定或 RESTORE 前舊資料）不啟動 */
	if (at_type.keepalive_no_data_period == 0 ||
		at_type.keepalive_send_period == 0 ||
		at_type.keepalive_send_count == 0) {
			/* 工程若未通過 atcmd_restore(void),重置. 這裡做出暫時默認值 */
		/* 經過kaconfig設置,就能改用新的設定值了,Joseph */
		at_type.keepalive_no_data_period = KEEPALIVE_WORK_NO_DATA_PERIOD; //KEEPALIVE_WORK_NO_DATA_PERIOD= 15
		at_type.keepalive_send_period = 3;
		at_type.keepalive_send_count = 3;
		return;
	}
}

/* 連線建立時武裝 per-conn keepalive 狀態（etherbridge.c uip_connected() 呼叫） */
boolean uip_keepalive_conn_arm(struct uip_conn *conn)
{
	#if CLOSE_STATE_STUDY
	uint8_t c;
	for (c = 0; c < UIP_CONNS; c++) {
		close_state[c] = CLOSE_IDLE;
	}
	#endif
	
	atcmd_tcpip_keepalive(at_type.keepalive_mode); //the subfunction the same to show it
	if (at_type.keepalive_mode) {
		uip_keepalive_conn_reset_activity(conn);
		return TRUE;
	}
	return FALSE;
}
#endif

#if 1
/* rx: keepalive
 */
void uip_keepalive_conn_rx_hook(struct uip_conn *conn)
{
#if NETPORT_VER_DATA_MODE_LOG || U2ETH_TEMP_DATA_MODE_LOG
	if (conn->appstate.bridge.ka_probe_cnt) {
		{
			atm_print("[KEEPALIVE] .rx ack) from dev:%u\r\n",
				HTONS(conn->rport));
		}
	}
#endif
	uip_keepalive_conn_reset_activity(conn);
}

#define BUFH  ((struct uip_tcpip_hdr *)&uip_buf[UIP_LLH_LEN])

/* RX 活動偵測：netconf_uip.c 的 process_uip_input() 於 uip_arp_ipin() 之後、
 * uip_input() 之前呼叫（此時 uip_buf 內容仍是剛收到的封包）。
 * 對端任何 inbound TCP 段（資料、純 ACK、FIN）都算活著，重置 idle 計時。
 * 注意：只認「收到對端的段」，本端主動送資料不重置（送出成功不代表對端活著）。 */
void uip_keepalive_rx_hook(void)
{
	uint8_t c;

	if (!at_type.keepalive_mode)
		return;
	if (uip_len < UIP_LLH_LEN + UIP_IPTCPH_LEN) /* 14 + 40 */
		return;
	if (BUFH->proto != UIP_PROTO_TCP)
		return;

	for (c = 0; c < UIP_CONNS; c++) {
		struct uip_conn *conn = &uip_conns[c];
		if (!tcp_bridge_conn_match(conn))
			continue;
		/* 4-tuple 比對：封包來源 = 該連線對端、目的埠 = 本地埠 */
		if (!uip_ipaddr_cmp(BUFH->srcipaddr, conn->ripaddr))
			continue;
		if (BUFH->srcport != conn->rport || BUFH->destport != conn->lport)
			continue;
#if KEEPALIVE_RX_DBG_EN
		/* 探測中才印：代表這個 inbound 段清掉了 pending probe（keepalive 回應）。
		 * 必須在下面把 ka_probe_cnt 歸 0 之前讀值。 */
		if (conn->appstate.bridge.ka_probe_cnt > 0)
			atm_print("[KEEPALIVE] rx reply, %u probes cleared, %d.%d.%d.%d:%u\n",
				conn->appstate.bridge.ka_probe_cnt,
				uip_ipaddr1(conn->ripaddr), uip_ipaddr2(conn->ripaddr),
				uip_ipaddr3(conn->ripaddr), uip_ipaddr4(conn->ripaddr),
				HTONS(conn->rport));
#endif
		uip_keepalive_conn_rx_hook(conn);
		return;
	}
}
#endif

/* TCP flag 巨集為 uip.c 私有定義，未輸出到 uip.h，此處自帶 */
#define UIP_KA_TCP_ACK  0x10

#if 1
/* 組出並送出一個 keepalive probe（seq = snd_nxt-1 的空 ACK 段）。
 * 組包順序關鍵：upper_layer_chksum() 的 TCP 長度取自 IP 標頭的 len 欄位
 * 而非 uip_len，故必須「先填 BUFH->len、再算 uip_tcpchksum()」。 */
void uip_keepalive_send_probe(struct uip_conn *conn, uint32_t timesto_send_probe)
{
	static u16_t ka_ipid = 0;
	int i;

	/* --- TCP 標頭 --- */
	for (i = 0; i < 4; i++)
		BUFH->seqno[i] = conn->snd_nxt[i];
	for (i = 3; i >= 0; i--) {
		if (BUFH->seqno[i] != 0) {
			BUFH->seqno[i]--;
			break;
		}
		BUFH->seqno[i] = 0xff; /* 借位 */
	}
	for (i = 0; i < 4; i++)
		BUFH->ackno[i] = conn->rcv_nxt[i];

	BUFH->srcport   = conn->lport;
	BUFH->destport  = conn->rport;
	BUFH->flags     = UIP_KA_TCP_ACK;
	BUFH->tcpoffset = (UIP_TCPH_LEN / 4) << 4;
	BUFH->wnd[0]    = (UIP_RECEIVE_WINDOW >> 8);
	BUFH->wnd[1]    = (UIP_RECEIVE_WINDOW & 0xff);
	BUFH->urgp[0]   = BUFH->urgp[1] = 0;

	/* --- IP 標頭 --- */
	BUFH->vhl   = 0x45;
	BUFH->tos   = 0;
	BUFH->len[0] = ((UIP_IPTCPH_LEN + 1) >> 8);
	BUFH->len[1] = ((UIP_IPTCPH_LEN + 1) & 0xff);
	BUFH->ipoffset[0] = BUFH->ipoffset[1] = 0;
	++ka_ipid;
	BUFH->ipid[0] = ka_ipid >> 8;
	BUFH->ipid[1] = ka_ipid & 0xff;
	BUFH->ttl   = UIP_TTL;
	BUFH->proto = UIP_PROTO_TCP;
	uip_ipaddr_copy(BUFH->srcipaddr, uip_hostaddr);
	uip_ipaddr_copy(BUFH->destipaddr, conn->ripaddr);

	/* --- Payload --- */
	uip_buf[UIP_LLH_LEN + UIP_IPTCPH_LEN] = 0x00;

	/* --- checksum：TCP 先（len 已填妥）、IP 後 --- */
	BUFH->tcpchksum = 0;
	BUFH->tcpchksum = ~(uip_tcpchksum());
	BUFH->ipchksum  = 0;
	BUFH->ipchksum  = ~(uip_ipchksum());

	/* --- 送出 --- */
	uip_len = UIP_IPTCPH_LEN + 1;
	uip_arp_out();
	tapdev_send();
	uip_len = 0;

#if NETPORT_VER_DATA_MODE_LOG || U2ETH_TEMP_DATA_MODE_LOG
	{	
		struct bridge_conn_state *ka = &conn->appstate.bridge;
		atm_print("\b"); //work with ka_spinner_show()
		atm_print("[KEEPALIVE] (expire %lu sec. probe %u to dev:%u\r\n",
			timesto_send_probe/1000,
			ka->ka_probe_cnt,
			HTONS(conn->rport));
	}
#endif
}

void uip_keepalive_poll(void)
{
	uint32_t now;
	uint8_t c;
	
	if (uip_close_pending_poll())
		return;

	if (!at_type.keepalive_mode || !tcp_connected)
		return;

	/* 防呆：period/count 為 0（未設定或 RESTORE 前舊資料）不啟動 */
	if (at_type.keepalive_no_data_period == 0 ||
		at_type.keepalive_send_period == 0 ||
		at_type.keepalive_send_count == 0)
		return;

	now = clock_time();

	for (c = 0; c < UIP_CONNS; c++) {
		struct uip_conn *conn = &uip_conns[c];
		struct bridge_conn_state *ka;
		uint32_t timesto_send_probe;

		if (!tcp_bridge_conn_match(conn))
			continue;

		ka = &conn->appstate.bridge;

	/* Update per‑connection close state based on bridge flags */
	#if CLOSE_STATE_STUDY
	if (ka->close_pending != BRIDGE_CLOSE_NONE) {
		close_state[c] = CLOSE_WAIT_ACK; // close requested, waiting for ACK
	} else {
		close_state[c] = CLOSE_IDLE; // no pending close
	}
	#endif

		if (ka->ka_probe_cnt == 0) {
#ifdef KEEPALIVE_RESET_ACTIVITY_FAST_TEST
			timesto_send_probe = (uint32_t)KEEPALIVE_FAST_NO_DATA_PERIOD * 1000UL;
#else
			timesto_send_probe = (uint32_t)at_type.keepalive_no_data_period * 1000UL;
#endif
		} else {
			timesto_send_probe = (uint32_t)at_type.keepalive_send_period * 1000UL;
		}

		if (ka->ka_probe_cnt == 0) {
			if ((uint32_t)(now - ka->ka_last_rx_ms) <
				(uint32_t)timesto_send_probe) {
				ka_spinner_show();
				continue;
			}
		} else {
			if ((uint32_t)(now - ka->ka_probe_ms) <
				(uint32_t)timesto_send_probe) {
				ka_spinner_show();
				continue;
			}

			if (ka->ka_probe_cnt >= at_type.keepalive_send_count) {
#if BRIDGE_KEEPALIVE_CLOSE_RST_EN
				ka->close_pending = BRIDGE_CLOSE_RST;
#else
				ka->close_pending = BRIDGE_CLOSE_FIN;
#endif

				uip_poll_conn(conn); /* 觸發 appcall 斷線分支（送 FIN 或 RST） */
				if (uip_len > 0) {
					uip_arp_out();
					tapdev_send();
				}

				atm_print("[KEEPALIVE] timeout, %u probes no response, close %d.%d.%d.%d:%u\r\n",
					ka->ka_probe_cnt,
					uip_ipaddr1(conn->ripaddr), uip_ipaddr2(conn->ripaddr),
					uip_ipaddr3(conn->ripaddr), uip_ipaddr4(conn->ripaddr),
					HTONS(conn->rport));
				ka->ka_probe_cnt = 0;
				continue;
			}
		}
		
		uip_keepalive_send_probe(conn, timesto_send_probe);
		ka->ka_probe_cnt++;
		ka->ka_probe_ms = now;
	}
}
#endif
#endif

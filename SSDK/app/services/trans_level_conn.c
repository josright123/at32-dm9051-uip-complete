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
#include "hal_system.h"

/* udp_raddr, is *p_ipaddr
 */
void udp_raddr_setup(uip_ipaddr_t *p_ipaddr)
{
	#if 1 //[use dnsc's. srvname's]
	if (at_type.dns_mode && at_type.dns_srvname_found) {
		memcpy(at_type.udp_raddr, at_type.srvname_saddr, sizeof(uip_ipaddr_t));
		at_type.udp_rport = at_type.dns_srvport;
	}
	#endif
	uip_ipaddr(*p_ipaddr, at_type.udp_raddr[0], at_type.udp_raddr[0] >> 8, at_type.udp_raddr[1], at_type.udp_raddr[1] >> 8);
}

extern void uip_arp_update(uint16_t *ipaddr, struct uip_eth_addr *ethaddr);
void add_arp_for_udp_bind(uip_ipaddr_t *p_ipaddr)
{
	/* role 5 interest in the connect-out server, jos
	 */
	u16_t ipad[2];
	struct uip_eth_addr ethaddr = {{0xff,0xff,0xff, 0xff,0xff,0xff}};
	memcpy(ipad, *p_ipaddr, sizeof(uip_ipaddr_t));
	uip_arp_update(ipad, &ethaddr);
}

struct uip_udp_conn *udp_server_listening(uint16_t u_lport)
{
	struct uip_udp_conn *conn;
	uip_ipaddr_t ipaddr;

	/* 建立 UDP listener，接受來自任何 client 的封包 */
	//if UDP port number same, then can enter!
	uip_ipaddr(ipaddr, 255, 255, 255, 255);
	conn = uip_udp_new(&ipaddr, 0);
	if (conn == NULL)
		return NULL; //no mes offer
	
	/* 本地 port = HTONS(at_type.u_lport)，這個值正是 uip.c 要比對的 lport */
	uip_udp_bind(conn, u_lport);
	conn->appstate.udp_conn_name = udp_udpconn_name[5]; //"udp_udplport_establish";
	conn->appstate.udpapp.bridge.to_show_udp_new = 0; //keep 0
	rotate_random_and_show(udp_udpconn_name[5]);

	/* 建立 UDP listener，接受來自任何 client 的封包 */
//#ifdef UPDATE_UDP
//	add_arp_for_udp_bind(&ipaddr); //no need, what arp table for mac: ffffff ffffff
//#endif
	return conn; //yes, it is OK to UDP to connect to (listen)~

//	/* 建立 UDP listener，接受來自任何 client 的封包 */
//	if (uip_udp_listen(HTONS(at_type.u_lport)))
//		welcome_page(); //atcmd_tcpip_role3_udplport_welcome_page();
}

struct uip_udp_conn *udp_server_listen_peer(uip_ipaddr_t *peer_ip, u16_t peer_port)
{
	struct uip_udp_conn *c;

	c = uip_udp_new(peer_ip, peer_port);
	if(c == NULL)
		return NULL;

	/* 使用不同本地 port 來區分 client */
	uip_udp_bind(c, HTONS(at_type.u_lport)); //e.g. HTONS(6100 + i)
	c->appstate.udp_conn_name = udp_udpconn_name[10]; //"udp_peer_connect_establish";
	c->appstate.udpapp.bridge.to_show_udp_new = 1;
#if ROLE3_UDP_LOG
	rotate_random_and_show(udp_udpconn_name[10]);
#endif
#if ROLE3_UDP_LOG
	atm_print("\r\n");
	atm_print("uip udp new: get_or_create_peer() new create\r\n");
#endif
	udp_conn_establish_log(c, HTONS(peer_port)); //log fuction in previous the establish funtiom
	return c;
}

struct uip_udp_conn *udp_server_listen(void) //(uip_ipaddr_t *p_ipaddr)
{
	atm_print("[no uised]\r\n");
	return NULL;

//	struct uip_udp_conn *conn;
//	uip_ipaddr_t ipaddr;

//	/* setup */
//	udp_raddr_setup(&ipaddr);

//	conn = uip_udp_new(&ipaddr, HTONS(at_type.udp_rport));
//	if (conn == NULL)
//		return NULL; //no mes offer
//	uip_udp_bind(conn, HTONS(at_type.u_lport));
//	conn->appstate.udp_conn_name = udp_udpconn_name[4]; //"udp_client_connect_establish";
//	rotate_random_and_show(udp_udpconn_name[4]);

//#ifdef UPDATE_UDP
//	add_arp_for_udp_bind(&ipaddr);
//#endif
//	return conn; //yes, it is OK to UDP to connect to (listen)~
}

struct uip_udp_conn *udp_client_dhcpc(void)
{
	struct uip_udp_conn *conn;
	uip_ipaddr_t addr;
	uip_ipaddr(addr, 255,255,255,255);
	conn = uip_udp_new(&addr, HTONS(DHCPC_SERVER_PORT));
	if (conn == NULL)
		return NULL; //no mes offer
    uip_udp_bind(conn, HTONS(DHCPC_CLIENT_PORT));
    conn->appstate.udp_conn_name = udp_udpconn_name[3]; //"udp_dhcpc_establish";
	conn->appstate.udpapp.bridge.to_show_udp_new = 0; //keep 0
//  rotate_random_and_show(udp_udpconn_name[3]);
	return conn;
}

struct uip_udp_conn *udp_client_resolv(void)
{
	struct uip_udp_conn *conn;
	uip_ipaddr_t ipaddr;
	uip_ipaddr(ipaddr, at_type.dns_saddr[0], (at_type.dns_saddr[0] >> 8), at_type.dns_saddr[1], (at_type.dns_saddr[1] >> 8));
	conn = uip_udp_new(&ipaddr, HTONS(53)); // by casted, (uip_ipaddr_t *)dnsserver
	if (conn == NULL)
		return NULL; //no mes offer
	//.conn->lport is HTONS(lastport);
	conn->appstate.udp_conn_name = udp_udpconn_name[2]; //"udp_resolv_establish";
	conn->appstate.udpapp.bridge.to_show_udp_new = 0; //keep 0
	rotate_random_and_show(udp_udpconn_name[2]);
	return conn;
}

struct uip_udp_conn *udp_client_type(const EtherBridge_t *p)
{
    struct uip_udp_conn *conn;
    conn = uip_udp_new((uip_ipaddr_t *)&p->ip_addr, HTONS(p->rport));
    if(conn != NULL) {
		uip_udp_bind(conn, HTONS(p->lport));
    }
    return conn;
}

struct uip_udp_conn *udp_client_discover(void) //(uip_ipaddr_t *p_ipaddr)
{
	struct uip_udp_conn *conn;
	uip_ipaddr_t ipaddr;

	/* setup */
	udp_raddr_setup(&ipaddr);

	conn = uip_udp_new(&ipaddr, HTONS(at_type.udp_rport));
	if (conn == NULL)
		return NULL; //no mes offer
	uip_udp_bind(conn, HTONS(udp_bind_local_port()));
	conn->appstate.udp_conn_name = udp_udpconn_name[4]; //"udp_client_connect_establish";
	conn->appstate.udpapp.bridge.to_show_udp_new = 1;
	rotate_random_and_show(udp_udpconn_name[4]);

#ifdef UPDATE_UDP
	add_arp_for_udp_bind(&ipaddr);
#endif
	return conn; //yes, it is OK to UDP to connect to (listen)~
}

struct ethip_hdr {
  struct uip_eth_hdr ethhdr;
  /* IP header. */
  uint8_t vhl, tos, len[2], ipid[2], ipoffset[2], ttl, proto;
  uint16_t ipchksum;
  uint16_t srcipaddr[2], destipaddr[2];
};

struct arp_entry {
  uint16_t ipaddr[2];
  struct uip_eth_addr ethaddr;
  uint8_t time;
};

#define IPBUF ((struct ethip_hdr *)&uip_buf[0])
#define BUF ((struct uip_eth_hdr *)&uip_buf[0])

#define TCPBUF ((struct uip_tcpip_hdr *)&uip_buf[UIP_LLH_LEN])
#define UDPBUF ((struct uip_udpip_hdr *)&uip_buf[UIP_LLH_LEN])
#define UDPBUF ((struct uip_udpip_hdr *)&uip_buf[UIP_LLH_LEN])
uint8_t arp_count = ARP_COUNT;
extern struct arp_entry arp_table[UIP_ARPTAB_SIZE];

static const char *tcp_state_name(uint8_t state)
{
	return 		(state == UIP_CLOSED) ? "CLOSED" :
				(state == UIP_SYN_RCVD) ? "SYN_RCVD" :
				(state == UIP_SYN_SENT) ? "SYN_SENT" :
				(state == UIP_ESTABLISHED) ? "ESTABLISHED" :
				(state == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
				(state == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
				(state == UIP_CLOSING) ? "CLOSING" :
				(state == UIP_TIME_WAIT) ? "TIME_WAIT" :
				(state == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN";
}

const char *Name_of_TCP_state(struct uip_conn *conn)
{
	return 		tcp_state_name(conn->tcpstateflags);
//	return 		(conn->tcpstateflags == UIP_CLOSED) ? "CLOSED" :
//				(conn->tcpstateflags == UIP_SYN_RCVD) ? "SYN_RCVD" :
//				(conn->tcpstateflags == UIP_SYN_SENT) ? "SYN_SENT" :
//				(conn->tcpstateflags == UIP_ESTABLISHED) ? "ESTABLISHED" :
//				(conn->tcpstateflags == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
//				(conn->tcpstateflags == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
//				(conn->tcpstateflags == UIP_CLOSING) ? "CLOSING" :
//				(conn->tcpstateflags == UIP_TIME_WAIT) ? "TIME_WAIT" :
//				(conn->tcpstateflags == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN";
}

/* Note : This function also require always called by "uip_arp_update"
 */
void arp_need_new(void) {
	arp_count = ARP_COUNT;
}

void dns_tag_new(void) {
	at_type.dns_srvname_found = 0;
}

uint8_t arp_need_limit(void) { //boolean
	if (arp_count) {
		arp_count--;
		return 1;
	}
	return 0; //FALSE
}

uint8_t tcp_arp_need(void) //boolean
{
	u16_t ipaddr[2];
	struct arp_entry *tabptr;
	int i;

	do {
#if 1
	  uip_ipaddr_t ipaddr_data;
	
	  /* role 0
	   */
	  uip_ipaddr(ipaddr_data, uip_ipaddr1(uip_conn->ripaddr), uip_ipaddr2(uip_conn->ripaddr),
				uip_ipaddr3(uip_conn->ripaddr), uip_ipaddr4(uip_conn->ripaddr));
	  /* role 1, 2
	   * either one is ok.
	   */
	  uip_ipaddr_copy(IPBUF->destipaddr, ipaddr_data);
#endif
	} while(0);

	do {
		/* Check if the destination address is on the local network. */
		if(!uip_ipaddr_maskcmp(IPBUF->destipaddr, uip_hostaddr, uip_netmask)) {
			/* Destination address was not on the local network, so we need to
			 use the default router's IP address instead of the destination
			 address when determining the MAC address. */
			uip_ipaddr_copy(ipaddr, uip_draddr);
		} else {
			/* Else, we use the destination IP address. */
			uip_ipaddr_copy(ipaddr, IPBUF->destipaddr);
		}
	} while(0);

	for(i = 0; i < UIP_ARPTAB_SIZE; ++i) {
		tabptr = &arp_table[i];
		if (uip_ipaddr_cmp(ipaddr, tabptr->ipaddr))
			break;
	}

	if(i == UIP_ARPTAB_SIZE) {
		#if HAPPEN_PEEK_ARP
		display_arp("ArpTable not FOUND");
		atm_print("NEED arp for %d.%d.%d.%d\r\n", uip_ipaddr1(IPBUF->destipaddr), uip_ipaddr2(IPBUF->destipaddr),
				uip_ipaddr3(IPBUF->destipaddr), uip_ipaddr4(IPBUF->destipaddr));
		#endif
		return 1;
	}
	return 0;
}

/* only UDP !!
 */
uint8_t udp_arp_need(void) //boolean
{
	u16_t ipaddr[2];
	struct arp_entry *tabptr;
	int i;
	
	#if UIP_CLOSE_DEBUG && 1
	atm_print("_uart_[%s] state=%s(0x%02x) uip_flags=0x%02x\r\n",
		uip_flag_desc(),
		Name_of_TCP_state(uip_conn),
//		(uip_conn->tcpstateflags == UIP_CLOSED) ? "CLOSED" :
//		(uip_conn->tcpstateflags == UIP_SYN_RCVD) ? "SYN_RCVD" :
//		(uip_conn->tcpstateflags == UIP_SYN_SENT) ? "SYN_SENT" :
//		(uip_conn->tcpstateflags == UIP_ESTABLISHED) ? "ESTABLISHED" :
//		(uip_conn->tcpstateflags == UIP_FIN_WAIT_1) ? "FIN_WAIT_1" :
//		(uip_conn->tcpstateflags == UIP_FIN_WAIT_2) ? "FIN_WAIT_2" :
//		(uip_conn->tcpstateflags == UIP_CLOSING) ? "CLOSING" :
//		(uip_conn->tcpstateflags == UIP_TIME_WAIT) ? "TIME_WAIT" :
//		(uip_conn->tcpstateflags == UIP_LAST_ACK) ? "LAST_ACK" : "UNKNOWN",
		uip_conn->tcpstateflags, uip_flags);
	atm_print("_uart_[%s] conn->rport %u conn->lport %u\r\n",
		uip_flag_desc(), HTONS(uip_udp_conn->rport), HTONS(uip_udp_conn->lport));
	#endif

	do {
#if 1
	  uip_ipaddr_t ipaddr_data;
	
	  /* role 3
	   */
	  uip_ipaddr(ipaddr_data, uip_ipaddr1(uip_udp_conn->ripaddr), uip_ipaddr2(uip_udp_conn->ripaddr),
				uip_ipaddr3(uip_udp_conn->ripaddr), uip_ipaddr4(uip_udp_conn->ripaddr));
	  /* role 4, 5
	   * either one is ok.
	   */
	  //uip_ipaddr(ipaddr_data, uip_ipaddr1(uip_udp_conn->ripaddr), uip_ipaddr2(uip_udp_conn->ripaddr),
	  //		uip_ipaddr3(uip_udp_conn->ripaddr), uip_ipaddr4(uip_udp_conn->ripaddr));
	  //uip_ipaddr(ipaddr_data, at_type.udp_raddr[0], at_type.udp_raddr[0] >> 8, at_type.udp_raddr[1], at_type.udp_raddr[1] >> 8);
	  uip_ipaddr_copy(UDPBUF->destipaddr, ipaddr_data);
#endif
	} while(0);

	do {
		/* Check if the destination address is on the local network. */
		if(!uip_ipaddr_maskcmp(IPBUF->destipaddr, uip_hostaddr, uip_netmask)) {
			/* Destination address was not on the local network, so we need to
			 use the default router's IP address instead of the destination
			 address when determining the MAC address. */
			uip_ipaddr_copy(ipaddr, uip_draddr);
		} else {
			/* Else, we use the destination IP address. */
			uip_ipaddr_copy(ipaddr, IPBUF->destipaddr);
		}
	} while(0);

	for(i = 0; i < UIP_ARPTAB_SIZE; ++i) {
		tabptr = &arp_table[i];
		if (uip_ipaddr_cmp(ipaddr, tabptr->ipaddr))
			break;
	}

	if(i == UIP_ARPTAB_SIZE) {
		//if (_arp_need_limit()) //1; or 0;
		//	return 1;
		#if HAPPEN_PEEK_ARP
		display_arp("ArpTable not FOUND");
		atm_print("NEED arp for %d.%d.%d.%d\r\n", uip_ipaddr1(IPBUF->destipaddr), uip_ipaddr2(IPBUF->destipaddr),
				uip_ipaddr3(IPBUF->destipaddr), uip_ipaddr4(IPBUF->destipaddr));
		#endif
		return 1;
	}

	//_arp_need_new();
	#if HAPPEN_PEEK_ARP
	display_arp("ArpTable had setuped FOUND");
	atm_print("Found for IP %d.%d.%d.%d\r\n", uip_ipaddr1(IPBUF->destipaddr), uip_ipaddr2(IPBUF->destipaddr),
			uip_ipaddr3(IPBUF->destipaddr), uip_ipaddr4(IPBUF->destipaddr));
	#endif
	return 0;
}

#if HAPPEN_PEEK_ARP || 1
void display_arp(char *head)
{
    if (head)
	atm_print("%s:\r\n", head);
    int k, i;
    for(k = 0; k < UIP_ARPTAB_SIZE; ++k) {
      struct arp_entry *tabptr;
      tabptr = &arp_table[k];
	  atm_print("N.%d tab->ethaddr.addr ", k);
	  for (i=0; i<6; i++)
		 atm_print("%02x ", tabptr->ethaddr.addr[i]);
	  atm_print("tab->ipaddr ");
	  atm_print("%d.%d.%d.%d\r\n", uip_ipaddr1(tabptr->ipaddr), uip_ipaddr2(tabptr->ipaddr),
				uip_ipaddr3(tabptr->ipaddr), uip_ipaddr4(tabptr->ipaddr));
    }
}
#endif

void display_udp_payload(uint8_t n) {
#ifdef TL_ROLE_TX_DBG
#if 0
	//display_tcp_payload(n);
#else
	 uint16_t u;
	uint16_t ppos = UIP_LLH_LEN + sizeof(struct uip_udpip_hdr); //(((uint16_t)(UDPBUF->len[0]) << 8) + UDPBUF->len[1]) + UIP_LLH_LEN;
	for (u = 0; (u < n) && ((u + ppos) < uip_len); u++)
		udp_print(" %02x", uip_buf[u + ppos]);
	udp_print(" : ");
	for (u = 0; (u < n) && ((u + ppos) < uip_len); u++)
		udp_print("%c", uip_buf[u + ppos]);
	udp_print("\r\n");
#endif
#endif
}

void display_role_tx(void)
{
#ifdef TL_ROLE_TX_DBG
  static uint8_t txc = 0;
  if ((at_type.role == ROLE_TCP_SERVER) || (at_type.role == ROLE_UDP_SCLIENT)) {
	 uint8_t u;
	 if(BUF->type == HTONS(UIP_ETHTYPE_ARP)) {
		udp_print("\r\n%s arp tx\r\n", role_config_string(at_type.role));
		 for (u = 0; u < 16; u++) {
			if (u == 8)
				udp_print(" ");
			udp_print(" %02x", uip_buf[u]); 
		 }
		 udp_print("\r\n");
	 } else {
		if (txc < 8) {
			txc++;

//			udp_print("%s to %d.%d.%d.%d tx\r\n", role_config_string(at_type.role),
//				uip_ipaddr1(IPBUF->destipaddr), uip_ipaddr2(IPBUF->destipaddr), 
//				uip_ipaddr3(IPBUF->destipaddr), uip_ipaddr4(IPBUF->destipaddr));  //IPBUF

			switch(at_type.role) {
//				case 0:
//				case 1:
//				case 2:
//					display_tcp_payload(8);
//					break;
				case ROLE_UDP_SERVER:
				case ROLE_UDP_DCLIENT:
				case ROLE_UDP_SCLIENT:
					display_udp_payload(8);
					break;
			}
		}
	 } //if.else
  }
#endif
}

/*
 * To: delete_udp_conn(HTONS(DHCPC_CLIENT_PORT), HTONS(DHCPC_SERVER_PORT));
  *    delete_udp_conn(HTONS(at_type.u_lport), HTONS(at_type.udp_rport));
 */
void display_udp_conn(char *head)
{
#if UPDATE_UDP_CONN_TBL_DBG
  //such as got newdata from UDP server (or client.)
	uint8_t c, n = 0;
	for(c = 0; c < UIP_UDP_CONNS; ++c) {
		if (uip_udp_conns[c].lport) {
			n++;
		}
			udp_print("%s.x.%u [udp conn lport %4u rport %4u : %d.%d.%d.%d]\r\n", head, UIP_UDP_CONNS,
				HTONS(uip_udp_conns[c].lport), HTONS(uip_udp_conns[c].rport),
				uip_ipaddr1(uip_udp_conns[c].ripaddr), uip_ipaddr2(uip_udp_conns[c].ripaddr),
				uip_ipaddr3(uip_udp_conns[c].ripaddr), uip_ipaddr4(uip_udp_conns[c].ripaddr));
	}
	udp_print("%s.x.%u [has %u udp conn]\r\n", head, UIP_UDP_CONNS, n);
#endif
}

void display_data(pfmode pfm, char *buf, size_t len) {
		int i;
		if (!len)
			return;
//		if (pfm == PF_MODE_CHAR)
		atm_print("="); //udp_print("=");
		if (pfm == PF_MODE_CHAR) {
			for (i=0; i< len; i++) {
//				if (i && !(i%8))
//					atm_print(" "); //udp_print(" ");
				atm_print("%c", buf[i]); //udp_print("%c", buf[i]); //g_u8RecData[i]
			}
		} else {
			for (i=0; i< len; i++) {
//				if (i && !(i%8))
//					atm_print(" ");
				atm_print("%02x ", buf[i]);
			}
			atm_print(";");
			for (i=0; i< len; i++) {
//				if (i && !(i%8))
//					atm_print(" ");
				if (buf[i] == '\r')
					atm_print("%s", "<\\r>"); //udp_print("%02x ", buf[i]); //g_u8RecData[i]
				else if (buf[i] == '\n')
					atm_print("%s", "<\\a>"); //udp_print("%02x ", buf[i]); //g_u8RecData[i]
				else
					atm_print("%c", buf[i]);
			}
		}
		atm_print("\r\n"); //udp_print("\r\n");
}

#if ATCMD_DBG_LOG
void display_str_state(int sta, char *loc, char *head) {
	static size_t endloc;
	if (!loc)
		return;
	if (sta)
		endloc = (size_t) loc + (size_t) gt_u32comRbytes;
	//=atm_print("//%s ", head, "Input command[%u] ", endloc - (size_t) loc);
	atm_print("//%s Input command[%u] ", head, endloc - (size_t) loc);
	//atm_print("//%s Input command[%u] ", head, endloc - (size_t) loc);
	// "//%s ", head= "u2eth"/or "mh2203 u2Eth"
	// "Input command[%u]",..
#if 0
	display_str(loc, endloc - (size_t) loc);
#endif
	display_data(PF_MODE_HEX, loc, endloc - (size_t) loc); //gt_u32comRbytes
}
#endif

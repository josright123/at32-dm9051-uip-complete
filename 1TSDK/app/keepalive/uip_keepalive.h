#ifndef __SSDK_UIP_KEEPALIVE_H__
#define __SSDK_UIP_KEEPALIVE_H__
#include "developer_conf.h"

//#define KEEPALIVE_FAST_NO_DATA_PERIOD	3
#define KEEPALIVE_WORK_NO_DATA_PERIOD	30
boolean uip_keepalive_conn_arm(struct uip_conn *conn);
void keepalive_init(void);
void uip_keepalive_poll(void);
void uip_keepalive_rx_hook(void);

#if 0
#include <stdint.h>
//.#include "uip_arp.h"
//#include "uip_keepalive_uip_close.h"
#include "main_control.h"

#define KEEPALIVE_FAST_NO_DATA_PERIOD	3
//#define KEEPALIVE_WORK_NO_DATA_PERIOD	30

boolean uip_keepalive_conn_arm(struct uip_conn *conn);
void uip_keepalive_send_probe(struct uip_conn *conn, uint32_t timesto_send_probe);
void uip_keepalive_conn_rx_hook(struct uip_conn *conn);

void keepalive_init(void);
void keepalive_update_send_seq(void);
void keepalive_update_recv_seq(void);
void keepalive_trans_function(void);
#endif

#endif /* __SSDK_UIP_KEEPALIVE_H__ */

#ifndef __APP_CALL__
#define __APP_CALL__

#include <stdint.h>
#include "uip_keepalive_data.h"

extern const char *udp_udpconn_name[];

#define CFG_TCP_APP_ENABLE
#define CFG_UDP_APP_ENABLE

#ifdef CFG_TCP_APP_ENABLE
#define HTTP_SERVER_SUPPORT
#define WEB_EN	1
#endif

#ifdef CFG_TCP_APP_ENABLE
#ifdef HTTP_SERVER_SUPPORT
#include "httpd.h"
#endif

typedef union {
    struct httpd_state httpd_app; /* http has NO keepalive */
    struct bridge_conn_state bridge; /* ka_probe_cnt, ... etc. Keepalive */
} Str_TCP_App_State;

typedef Str_TCP_App_State uip_tcp_appstate_t;
#else
    typedef int uip_tcp_appstate_t;
#endif

#ifdef CFG_UDP_APP_ENABLE
#define DHCPC_EN	1 //0 //1
#include "dhcpc.h"
#include "resolv.h"

typedef union {
    struct bridge_conn_state bridge;
} Str_UDP_App_State;

struct udp_state {
    const char *udp_conn_name;
    Str_UDP_App_State udpapp;
};

typedef struct udp_state uip_udp_appstate_t;
#else
    typedef int uip_udp_appstate_t;
#endif

uint16_t udp_bind_local_port(void); // all same from

void tcp_appcall(void);
#ifndef UIP_APPCALL
#define UIP_APPCALL	tcp_appcall
#endif

void udp_appcall(void);
#ifndef UIP_UDP_APPCALL
#define UIP_UDP_APPCALL	udp_appcall
#endif

extern uint8_t EthernetInitDoneFlag;
extern char dhs_staus_msg[64];

typedef enum {
  SLIENCE_IPCONFIG = 0,
  DISPLAY_IPCONFIG,
} ipcfg_type_t;

void dns_client_init(void);
void EthernetInit_Start(uint8_t show, uint8_t show_ipconfig);
void EthernetInit_Done(void);
#endif

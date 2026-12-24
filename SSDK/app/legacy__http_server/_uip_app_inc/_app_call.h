
#ifndef __APP_CALL__
#define __APP_CALL__

void DataPrintf(uint8_t *Buff, uint32_t BuffSize);
int SER_PUTC(int ch);

#define TCP_APP_EN      1 //Enable TCP Application, if no any TCP App disable it

#define UDP_APP_EN        1 //Enable UDP Application, if no any UDP App disable it

/*--------------------- TCP APP ---------------------------------------*/
#if TCP_APP_EN

 #define WEB_EN				1	//WEBSERVER

#include "httpd.h" //connect to #include "httpd.h"

	typedef struct httpd_state HTTP_Type;

	typedef union
	{
		int tcp_app;
		HTTP_Type HTTP_APP;
	} Str_TCP_App_State;

	typedef Str_TCP_App_State uip_tcp_appstate_t;

#else //TCP_APP_EN
	#include "httpd.h" //connect to #include "httpd.h"
	typedef struct httpd_state uip_tcp_appstate_t;
#endif //TCP_APP_EN

/*--------------------- UIP APPCALL ---------------------------------------*/
#ifdef UIP_APPCALL
#undef UIP_APPCALL
#endif //UIP_APPCALL

#define UIP_APPCALL tcp_appcall

/*--------------------- UDP APP ---------------------------------------*/
#if UDP_APP_EN

 #define DHCPC_EN        1 //0 //1 //1: enable DHCP client, 0: use static IP

 #include "dhcpc.h"
 #include "resolv.h"

 typedef union
 {
	int uip_udp_appstate_t;
	struct dhcpc_state dhcpc_app;
 } Str_UDP_App_State;

 typedef Str_UDP_App_State uip_udp_appstate_t;
#else //UDP_APP_EN
 typedef int uip_udp_appstate_t;
#endif //UDP_APP_EN

/*--------------------- UIP UDP APPCALL ---------------------------------------*/
#ifdef UIP_UDP_APPCALL
#undef UIP_UDP_APPCALL
#endif //UIP_UDP_APPCALL

#define UIP_UDP_APPCALL udp_appcall

void tcp_appcall(void);
void udp_appcall(void);
void debug_appcall(char *dbgHead);
void debug_appcall_after(char *dbgHead);

extern char dhs_staus_msg[64];

#endif /* __APP_CALL__ */

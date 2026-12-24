#ifndef __SSDK_UDP_ECHO_H__
#define __SSDK_UDP_ECHO_H__

#define UDP_COMMAND_L_PORT			7
#define UDP_COMMAND_LOCAL_PORT	0

void udp_echo_init(void);
void net_show_udp_echo(void);
void udp_echo_appcall(void);

extern struct uip_udp_conn *echo_conn;

#endif /* __SSDK_UDP_ECHO_H__ */

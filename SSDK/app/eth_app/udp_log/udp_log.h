#ifndef __SSDK_UDP_LOG_H__
#define __SSDK_UDP_LOG_H__

void udp_log_init_r0(void);
//
struct uip_udp_conn *udp_log_init(const EtherBridge_t *config);
void net_show_udp_log(void);
void udp_log_send(void);
void udp_log_appcall(void);
void udp_log_putc(char c);

extern struct uip_udp_conn *log_udp_conn;

#endif /* __SSDK_UDP_LOG_H__ */

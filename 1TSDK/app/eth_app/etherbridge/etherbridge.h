#ifndef __SSDK_ETH_BRIDGE_H__
#define __SSDK_ETH_BRIDGE_H__

#include "sdk_types.h"
#include "atcommand.h"

typedef enum {BUF_NO0 = 0, BUF_NO1 = 1} BUF_NO;

extern BUF_NO Free_Buf_Now;
extern BUF_NO Full_Buf_Now;
extern boolean Buf_Ok;
extern char reconn_addr[64];
extern char reconn_msg_tmp[];

//void atm_resp_to_usart(char *data, int len);
void echo_init_and_udp_print_init(uint8_t show_ipconfig);

struct uip_conn *uip_tcp_connect(uip_ipaddr_t *ripaddr, u16_t rport);
void uip_tcp_disconnect(uint8_t use_rst);
void u2eth_disconnect(void);

void atcmd_tcpip_role0_tcplport_welcome_page(void);
void atcmd_tcpip_role3_udplport_welcome_page(void);
void tcp_role_1_2_client_welcome_lines(void); //(struct uip_conn *conn);
void udp_role5_client_welcome_page(uint8_t on_role);
void welcome_page(void);
void quit_page(void);
void status_page(uint8_t essential);
void show_connects_page(void);
//void show_dumps_page(void);

void bridge_role_init(void);
void bridge_init(void);
void set_timer_tcp_reconnect(char *head);
//void reach_timer_tcp_reconnect(void);
void tcp_bridge_appcall(void);
void udp_server_ripaddr_255_appcall(void);
void udp_server_appcall(void);
void udp_bridge_appcall_role_4_5(void);
void senddata(const void *data, int len);
uint8_t recv_cmd_auto_disconnect(uint8_t state);
void uart_tx(uint8_t flag);
void set_every_transfering_data_flags(void);
void atcmd_uart_echo_erase(void);
void uart_handle_trans_mode_char(uint8_t c);
void uart_handle_cmd_mode_char(uint8_t c);
void set_conn_private_flag(struct bridge_conn_state *ka, uint8_t val);
void set_udp_conn_private_flag(struct bridge_conn_state *udp_priv, uint8_t val);
uint8_t is_tcp_trans_all_clear(void);
uint8_t is_udp_trans_all_clear(void);
void clear_trans_uart_pending(void);
void close_trans_quick_ok(void);
void non_trans_ok(void);
uint8_t count_tcp_uart_tx_conn_except(const struct uip_conn *self);
uint8_t tcp_bridge_conn_match(const struct uip_conn *conn);
void list_tcp_still_init(char *head);
void list_udp_conn(char *head);
uint8_t is_udp_conn_rdy(void);
uint8_t is_udp_conn_establish(void);
void udp_conn_establish_log(struct uip_udp_conn *c, uint16_t uport);
void show_role_connections(char *head);
uint8_t check_udp_conn(char *head);
void delete_udp_r_conn(uint16_t rport);
err_t ethernetif_output(void);
void udp_quit_current_clear(struct uip_udp_conn *udp_conn);
void udp_server_init_peer(void);
void udp_server_current_peer_clear(struct uip_udp_conn *udp_conn);
void list_all_peers(char *head);

//void u2eth_rx_isr_push_byte(uint8_t b);

void tcp_uart_function_layer(void); //(struct bridge_conn_state *ka);
void udp_uart_function_layer(void);
void udp_uart_function_layer_send(struct bridge_conn_state *udp_priv);

#endif //__SSDK_ETH_BRIDGE_H__

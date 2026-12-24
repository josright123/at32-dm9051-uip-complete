#ifndef TRANS_STRINGS_H
#define TRANS_STRINGS_H

#include <stdint.h>
#include "uip.h"

extern const char *TRANSLEVEL_STR[];
extern const char *ROLEMODE_STR[];

// Prototypes for role string helpers
const char *role_config_string(uint8_t role);
const char *role_desc_string(uint8_t role);

void display_role(uint8_t role);
void display_keepalive(uint8_t sw);
void display_keepalive_no_data_period(uint8_t db);
void display_keepalive_send_period(uint8_t db);
void display_keepalive_send_count(uint8_t db);
void atm_resp_srvname(char *srvname, int srvname_len, char *portnum_str);
void atm_dns_srvpath(char *srvpath, int srvpath_len);
void atm_resp_mac(uint8_t *macaddr);
void display_baud_mode(uint32_t baudrate, uint8_t wordlen, uint8_t parity, uint8_t stop);
void atcmd_show_conn_line(const char *key, uip_ipaddr_t ipaddr,
	uint16_t port);
void atcmd_show_dns_block(uint8_t state);

#endif // TRANS_STRINGS_H

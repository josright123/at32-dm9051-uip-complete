#ifndef __SSDK_RESOLV_H__
#define __SSDK_RESOLV_H__

void resolv_appcall(void);
#include "uipopt.h"
void resolv_found(char *name, u16_t *ipaddr);
void resolv_conf(void); //(u16_t *dnsserver);
u16_t *resolv_getserver(void);
void resolv_init(void);
u16_t *resolv_lookup(char *name);
void resolv_query(char *name);

#endif /* __SSDK_RESOLV_H__ */

#ifndef __SSDK_UIP_KEEPALIVE_UIP_CLOSE_H__
#define __SSDK_UIP_KEEPALIVE_UIP_CLOSE_H__

#include <stdint.h>
#include "uip.h"

/* keepalive_code.h 
 */
void request_bridge_fin_ack(uint8_t c);
//int bridge_close_cycle_completed(void);

void handle_keepalive_close_pending(uint8_t c);
uint8_t uip_close_pending_poll(void);

#endif /* __SSDK_UIP_KEEPALIVE_UIP_CLOSE_H__ */

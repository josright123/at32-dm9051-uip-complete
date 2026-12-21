#ifndef __ETH_H
#define __ETH_H

#ifdef __cplusplus
 extern "C" {
#endif

//#include <stdint.h>
//#include "sdk_types.h"

/* ========================================================================== */
/* Ethernet interface functions                                               */
/* ========================================================================== */
//const uint8_t *init_manager_dispatch_w(const uint8_t *adr);
uint16_t rx_manager_dispatch_w(uint8_t *buf);
/* Legacy adapter compatibility; current TSDK adapters call dm9051_tx(). */
void tx_manager_dispatch_w(uint8_t *buffer, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* __ETH_H */

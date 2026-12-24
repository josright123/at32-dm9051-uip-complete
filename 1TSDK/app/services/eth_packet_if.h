#ifndef __ETH_PACKET_IF_H__
#define __ETH_PACKET_IF_H__

#include <stdint.h>

//int netdev_low_level_config(void);
//uint16_t netdev_low_level_probe(void);
//const uint8_t *netdev_low_level_init(const uint8_t *adr, const uint8_t *randadr);
uint32_t netdev_low_level_random(void);

#endif //__ETH_PACKET_IF_H__

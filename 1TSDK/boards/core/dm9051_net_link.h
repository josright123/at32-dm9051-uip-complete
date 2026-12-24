#ifndef TSDK_BOARD_DM9051_NET_LINK_H
#define TSDK_BOARD_DM9051_NET_LINK_H

#include <stdint.h>

uint16_t bsp_net_get_link_status(void);

/* Compatibility symbol for project configs that still call net_link_update(). */
uint16_t net_link_update(void);

#endif

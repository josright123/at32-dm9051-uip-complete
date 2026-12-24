#include "dm9051.h"
#include "dm9051_net_link.h"

uint16_t bsp_net_get_link_status(void)
{
	return (dm9051_status() & DM9051_STATUS_LINK_UP_MASK) != 0U;
}

uint16_t net_link_update(void)
{
	return bsp_net_get_link_status();
}

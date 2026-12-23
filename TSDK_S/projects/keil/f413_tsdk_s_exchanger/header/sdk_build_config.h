#ifndef __SDK_BUILD_CONFIG_H__
#define __SDK_BUILD_CONFIG_H__

#include "net_config.h"

/*
 * Lightweight centralized build configuration for the current
 * production Keil target. This header intentionally does not replace
 * existing IncludeInBuild selection yet; it only documents and
 * centralizes the active top-level build identity.
 */

#define SDK_BUILD_TARGET_NAME        "SPI_UIP_F413"

#define SDK_BOARD_F414             	 1
#define SDK_BUILD_BOARD_F413       	 SDK_BOARD_F414

#define SDK_NET_STACK_UIP            1
#define SDK_BUILD_NET_STACK_UIP      SDK_NET_STACK_UIP

#define SDK_BUILD_ACTIVE_MCU         MCU_F413 //MCU_F403A //MCU_MH2203
#define SDK_BUILD_ACTIVE_STACK       STACK_UIP

#define SDK_DM9051_PORT_BITBANG      1
#define SDK_DM9051_PORT_SPI1         2
#define SDK_DM9051_PORT_SPI1_DMA     3

/* Current production build keeps SPI1 DMA as the active low-level port. */
#define SDK_BUILD_DM9051_PORT        SDK_DM9051_PORT_SPI1_DMA
/* The F413 Keil project selects the GPIO bit-bang interface. */
//#define SDK_BUILD_DM9051_PORT        SDK_DM9051_PORT_BITBANG

#ifndef ACTIVE_MCU
#define ACTIVE_MCU                   SDK_BUILD_ACTIVE_MCU
#endif

#ifndef ACTIVE_STACK
#define ACTIVE_STACK                 SDK_BUILD_ACTIVE_STACK
#endif

#ifndef USE_UIP
#define USE_UIP                      1
#endif

#define UDP_LOG_EN					0 //1

#endif /* __SDK_BUILD_CONFIG_H__ */

#ifndef __BOARD_DEF_H
#define __BOARD_DEF_H

#include "at32f413.h" //#include "delay.h"
//#include "at32f413_board.h" //"at32f403a_407_board.h" //"mh2203_board.h"
//#include "ticks_f413.h" //"ticks_2203.h"

/* 供 adapters/uip/netconf_uip.c 的開機橫幅使用；每個專案各自的
 * board_def.h 提供一份，netconf_uip.c 不再用 #if ACTIVE_MCU 判斷。 */
#define PROJECT_MCU_NAME  "AT32F413"

#endif //__BOARD_DEF_H

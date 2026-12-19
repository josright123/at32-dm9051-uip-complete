/*
 * Copyright (c) 2006, Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * This file is part of the uIP TCP/IP stack
 *
 * $Id: clock-arch.c,v 1.2 2006/06/12 08:00:31 adam Exp $
 */

/**
 * \file
 *         Implementation of architecture-specific clock functionality
 * \author
 *         Adam Dunkels <adam@sics.se>
 */
#include <stdint.h>
//#include <string.h>
typedef uint32_t  u32_t;

//#ifndef __SYSTEM_2030_H__
//#include "system_2030.h"
//#endif
#include "clock-arch.h"

/* Timer update dispatcher (migrated from netconf_main.c) */

//#include "developer_conf.h" of
/* System Timer Source Options */
#define PRIMARY_TIMER_SRC_TMR5            	0  /* 0: TMR5 */
#define PRIMARY_TIMER_SRC_SYSTICK         	1  /* 1: SYSTICK */
/* Timer identity */
typedef enum {
    TIMER_SRC_TMR5    = PRIMARY_TIMER_SRC_TMR5,
    TIMER_SRC_SYSTICK = PRIMARY_TIMER_SRC_SYSTICK
} sys_timer_id_t;

//#include "hal_system.h"

/*
 * Board/system time globals live here so the uIP port remains an adapter layer
 * instead of owning the runtime clock state for the entire target.
 */
volatile uint32_t all_local_time = 0;
volatile u32_t g_RunTime = 0;

u32_t lwip_sys_now = 0; //extern uint32_t lwip_sys_now;
extern volatile uint32_t all_local_time;
extern volatile uint32_t g_RunTime; //JJ-Comp

void clock_time_update(uint32_t period_ms);  /* forward declaration */
//static sys_timer_id_t primary_timer_id_cached = (sys_timer_id_t)CFG_PRIMARY_TIMER_SRC;

void time_update(sys_timer_id_t caller_id)
{
//    if (caller_id == primary_timer_id_cached)
//    {
        clock_time_update(SYSTEMTICK_PERIOD_MS10);
		//#if 0
        //hal_board_mstick_handler(SYSTEMTICK_PERIOD_MS10);
		//#endif
//    }
}

void clock_time_update(uint32_t period_ms)
{
        all_local_time += period_ms;
        lwip_sys_now += period_ms; //SYSTEMTICK_PERIOD_MS10;
        g_RunTime++;
}

/* Tobe called by main-loop!!
 */
uint32_t atp_mstick(void)
{
    return all_local_time;
}

/*---------------------------------------------------------------------------*/
clock_time_t
clock_time(void)
{
  //struct timeval tv;
  //struct timezone tz;

  //gettimeofday(&tv, &tz);

  //return tv.tv_sec * 1000 + tv.tv_usec / 1000;
	
	return lwip_sys_now;
  //return g_RunTime;
}
/*---------------------------------------------------------------------------*/

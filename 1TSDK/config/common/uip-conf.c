/**
 * \addtogroup uipopt
 * @{
 */

/**
 * \name Project-specific configuration options
 * @{
 *
 * uIP has a number of configuration options that can be overridden
 * for each project. These are kept in a project-specific uip-conf.h
 * file and all configuration names have the prefix UIP_CONF.
 */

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
 * $Id: uip-conf.h,v 1.6 2006/06/12 08:00:31 adam Exp $
 */

/**
 * \file
 *         An example uIP configuration file
 * \author
 *         Adam Dunkels <adam@sics.se>
 */

#include <string.h>
#include <stdio.h>
#include "uip.h"

#ifndef __UIP_CONF_H__
#define __UIP_CONF_H__

#if TCP_APP_EN
 //Functions already put into uip.c, jj. Or otherwise, Here put here uip-conf.c, jj.
 //void tcp_conn_list(char *HeadStr, u8_t nConnShow);
#elif 0
 #define tcp_conn_list(headstr, nconnshow) //ever
#else
void tcp_conn_list(char *HeadStr, u8_t nConnShow)
{
#if 0
	u8_t c;
	const char *ztcp_state[1+UIP_LAST_ACK] = {
		"UIP_CLOSED",
		"UIP_SYN_RCVD",
		"UIP_SYN_SENT",
		"UIP_ESTABLISHED",
		"UIP_FIN_WAIT_1",
		"UIP_FIN_WAIT_2",
		"UIP_CLOSING",
		"UIP_TIME_WAIT",
		"UIP_LAST_ACK",
	};
	if (HeadStr)
		udp_print("[uip][MAX_CONNECTIONS %d] tcpstateflags list (%s)\r\n", UIP_CONNS, HeadStr);
	else
		udp_print("[uip][MAX_CONNECTIONS %d] tcpstateflags list\r\n", UIP_CONNS);
	for(c = 0; c < UIP_CONNS && c < nConnShow; ++c) {
		u8_t umask = uip_conns[c].tcpstateflags & UIP_TS_MASK;
		/*#define uip_stopped(conn)   ((conn)->tcpstateflags & UIP_STOPPED)*/
		if (uip_conns[c].tcpstateflags & UIP_STOPPED)
			udp_print("[uip] STOPPED ON: uip_conns[%d]->tcpstateflags= 0x%x", c, uip_conns[c].tcpstateflags);
		else
			udp_print("[uip] uip_conns[%d]->tcpstateflags= 0x%x", c, uip_conns[c].tcpstateflags);
		//if (uip_conns[c].tcpstateflags == UIP_CLOSED)
			//udp_print(" UIP_CLOSED");
		//else {
			//if (uip_conns[c].tcpstateflags == UIP_SYN_SENT) udp_print(" UIP_SYN_SENT");
			//else if (uip_conns[c].tcpstateflags == UIP_ESTABLISHED) udp_print(" UIP_ESTABLISHED");
			//else if (uip_conns[c].tcpstateflags) udp_print(" UIP_TCP_CHECKING");
			if (umask <= UIP_LAST_ACK)
				udp_print(" %s", ztcp_state[umask]);
			else 
				udp_print(" UIP_TCP_UNKNOW (check flags = 0x%x !)", uip_conns[c].tcpstateflags);
		//}
		udp_print("\r\n");
	}
#endif
}
#endif

#endif /* __UIP_CONF_H__ */

/** @} */
/** @} */

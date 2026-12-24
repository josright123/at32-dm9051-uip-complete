/*
 * Copyright (c) 2001-2003 Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 *
 * Author: Simon Goldschmidt
 *
 */
#ifndef LWIP_HDR_LWIPOPTS_H
#define LWIP_HDR_LWIPOPTS_H

// -JJ.ADD

#define HTTPD_INIT_CODE 					1 //1
#define HTTPD_CALL_FS						1 //0
#if 1
//#define HTTPD_JJ_DYNAMIC_FSDATA			1  /* x2web 1 */ //1
#define HTTPD_USE_CUSTOM_FSDATA				1  //0 //1  /* x2web 1, used in "httpd_opts.h" */ //0 //1
#endif

// -

//#define LWIP_TESTMODE                   0

#define LWIP_IPV4                         1
//#define LWIP_TIMERS                     0

//#define LWIP_CHECKSUM_ON_COPY           1
//#define TCP_CHECKSUM_ON_COPY_SANITY_CHECK 1
//#define TCP_CHECKSUM_ON_COPY_SANITY_CHECK_FAIL(printfmsg) LWIP_ASSERT("TCP_CHECKSUM_ON_COPY_SANITY_CHECK_FAIL", 0)

/* We link to special sys_arch.c (for basic non-waiting API layers unit tests) */
#define NO_SYS                           1
#define SYS_LIGHTWEIGHT_PROT             0
#define LWIP_NETCONN                     !NO_SYS
#define LWIP_SOCKET                      !NO_SYS
#define LWIP_NETCONN_FULLDUPLEX          LWIP_SOCKET
#define LWIP_NETBUF_RECVINFO             1
#define LWIP_HAVE_LOOPIF                 1
#define LWIP_NETIF_LINK_CALLBACK         1
//#define TCPIP_THREAD_TEST

/* System Timer Source Options */
//#define PRIMARY_TIMER_SRC_TMR5            0
//#define PRIMARY_TIMER_SRC_SYSTICK         1

/* Timer identity  matched directly to PRIMARY_TIMER_SRC options from lwipopts.h.
 * TIMER_SRC_SYSTICK => passed by SysTick_Handler
 * TIMER_SRC_TMR5    => passed by TMR5_GLOBAL_IRQHandler */
//typedef enum {
//    TIMER_SRC_TMR5    = PRIMARY_TIMER_SRC_TMR5,
//    TIMER_SRC_SYSTICK = PRIMARY_TIMER_SRC_SYSTICK
//} sys_timer_id_t;

/* Enable DHCP to test it, disable UDP checksum to easier inject packets */
#define LWIP_DHCP                        0 //1 //0
#define LWIP_PTP                         0 /* disabled to save RAM */
#define RXHDL_OLD						 0 /* Fixed Mark, don't change this */
#define RXHDL_V51						 !RXHDL_OLD //RXHDL_OLD //!RXHDL_OLD
//#define CFG_PRIMARY_TIMER_SRC             PRIMARY_TIMER_SRC_SYSTICK  /* Options: PRIMARY_TIMER_SRC_TMR5, PRIMARY_TIMER_SRC_SYSTICK */

/* Minimal changes to opt.h required for tcp unit tests: */
/* TCP Maximum segment size. */

#define TCP_MSS                          (1500 - 40)	  /* TCP_MSS = (Ethernet MTU - IP header size - TCP header size) */
/* MEM_ALIGNMENT: should be set to the alignment of the CPU for which
   lwIP is compiled. 4 byte alignment -> define MEM_ALIGNMENT to 4, 2
   byte alignment -> define MEM_ALIGNMENT to 2. */
#define MEM_ALIGNMENT           4
/* RAM-saving: 4 KB heap fits in STM32F103VB (20 KB) and STM32F103ZE (64 KB).
 * Raise to (16*1024) on a 64 KB+ device for better TCP throughput. */
#define MEM_SIZE                         (4*1024)
#define TCP_SND_QUEUELEN                 (4 * TCP_SND_BUF)/TCP_MSS
#define MEMP_NUM_TCP_SEG                 TCP_SND_QUEUELEN
#define TCP_SND_BUF                      (2 * TCP_MSS)
#define TCP_WND                          (1 * TCP_MSS)
#define LWIP_WND_SCALE                   0
#define TCP_RCV_SCALE                    0
/* RAM-saving: 4 pbufs of 1536 bytes = 6 KB; sufficient for ping + basic TCP. */
#define PBUF_POOL_SIZE                   4
#define PBUF_POOL_BUFSIZE                1536
//#define TCP_QUEUE_OOSEQ         0

/* ---------- TCP options ---------- */
#define LWIP_TCP                         1
#define TCP_TTL                          255

/* Disable IGMP and MDNS to save RAM (~2 KB combined) */
#define LWIP_IGMP                        0
#define LWIP_MDNS_RESPONDER              0
#define LWIP_NUM_NETIF_CLIENT_DATA       0

/* Minimal changes to opt.h required for etharp unit tests: */
#define ETHARP_SUPPORT_STATIC_ENTRIES    1

#define MEMP_NUM_SYS_TIMEOUT             LWIP_NUM_SYS_TIMEOUT_INTERNAL

/* Disable MIB2 stats to save RAM */
#define MIB2_STATS                       0

/* netif tests want to test this, so enable: */
//#define LWIP_NETIF_EXT_STATUS_CALLBACK  1

/* Check lwip_stats.mem.illegal instead of asserting */
#define LWIP_MEM_ILLEGAL_FREE(msg)       /* to nothing */

//#define CHECKSUM_BY_HARDWARE
#ifdef CHECKSUM_BY_HARDWARE
  /* CHECKSUM_GEN_IP==0: Generate checksums by hardware for outgoing IP packets.*/
  #define CHECKSUM_GEN_IP                 0
  /* CHECKSUM_GEN_UDP==0: Generate checksums by hardware for outgoing UDP packets.*/
  #define CHECKSUM_GEN_UDP                0
  /* CHECKSUM_GEN_TCP==0: Generate checksums by hardware for outgoing TCP packets.*/
  #define CHECKSUM_GEN_TCP                0
  /* CHECKSUM_CHECK_IP==0: Check checksums by hardware for incoming IP packets.*/
  #define CHECKSUM_CHECK_IP               0
  /* CHECKSUM_CHECK_UDP==0: Check checksums by hardware for incoming UDP packets.*/
  #define CHECKSUM_CHECK_UDP              0
  /* CHECKSUM_CHECK_TCP==0: Check checksums by hardware for incoming TCP packets.*/
  #define CHECKSUM_CHECK_TCP              0

//  /* CHECKSUM_CHECK_ICMP==0: Check checksums by hardware for incoming ICMP packets.*/
//  #define CHECKSUM_GEN_ICMP               0
  /* CHECKSUM_CHECK_ICMP==1: Check checksums by hardware for incoming ICMP packets.*/
  #define CHECKSUM_GEN_ICMP               1
#else
  /* CHECKSUM_GEN_IP==1: Generate checksums in software for outgoing IP packets.*/
  #define CHECKSUM_GEN_IP                 1
  /* CHECKSUM_GEN_UDP==1: Generate checksums in software for outgoing UDP packets.*/
  #define CHECKSUM_GEN_UDP                1
  /* CHECKSUM_GEN_TCP==1: Generate checksums in software for outgoing TCP packets.*/
  #define CHECKSUM_GEN_TCP                1
  /* CHECKSUM_CHECK_IP==1: Check checksums in software for incoming IP packets.*/
  #define CHECKSUM_CHECK_IP               1
  /* CHECKSUM_CHECK_UDP==1: Check checksums in software for incoming UDP packets.*/
  #define CHECKSUM_CHECK_UDP              1
  /* CHECKSUM_CHECK_TCP==1: Check checksums in software for incoming TCP packets.*/
  #define CHECKSUM_CHECK_TCP              1

//  /* CHECKSUM_GEN_IP==0: Generate checksums by hardware for outgoing IP packets.*/
//  #define CHECKSUM_GEN_IP                 0
//  /* CHECKSUM_GEN_UDP==0: Generate checksums by hardware for outgoing UDP packets.*/
//  #define CHECKSUM_GEN_UDP                0
//  /* CHECKSUM_GEN_TCP==0: Generate checksums by hardware for outgoing TCP packets.*/
//  #define CHECKSUM_GEN_TCP                0
//  /* CHECKSUM_CHECK_IP==0: Check checksums by hardware for incoming IP packets.*/
//  #define CHECKSUM_CHECK_IP               0
//  /* CHECKSUM_CHECK_UDP==0: Check checksums by hardware for incoming UDP packets.*/
//  #define CHECKSUM_CHECK_UDP              0
//  /* CHECKSUM_CHECK_TCP==0: Check checksums by hardware for incoming TCP packets.*/
//  #define CHECKSUM_CHECK_TCP              0

  /* CHECKSUM_CHECK_ICMP==1: Check checksums by hardware for incoming ICMP packets.*/
  #define CHECKSUM_GEN_ICMP               1
#endif

#include <stdint.h>

/* ��? fd_set ?�???�������??�� */
#ifndef FD_SET
typedef struct {
    int dummy;   /* ??��?�?�'? */
} fd_set;
#endif

/* ��? in_addr_t��libartnet ??�� */
typedef uint32_t in_addr_t;

#endif /* LWIP_HDR_LWIPOPTS_H */

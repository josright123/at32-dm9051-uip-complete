#ifndef LWIP_HDR_LWIPOPTS_H
#define LWIP_HDR_LWIPOPTS_H

#define NO_SYS                          1
#define SYS_LIGHTWEIGHT_PROT            0

#define LWIP_IPV4                       1
#define LWIP_IPV6                       0
#define LWIP_ARP                        1
#define LWIP_ICMP                       1
#define LWIP_RAW                        1
#define LWIP_UDP                        0 //0/1
#define LWIP_TCP                        0 //1
#define LWIP_DHCP                       0 //0/1
#define LWIP_HTTPD_CGI                  0
#define LWIP_HTTPD_CUSTOM_AT32_SERVER   0 //0/1
#define LWIP_AUTOIP                     0
#define LWIP_IGMP                       0
#define LWIP_DNS                        0
#define LWIP_NETCONN                    0
#define LWIP_SOCKET                     0
#define IP_REASSEMBLY                   0
#define IP_FRAG                         0

#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        (4 * 1024)
#define PBUF_POOL_SIZE                  4
#define PBUF_POOL_BUFSIZE               1536

#define LWIP_STATS                      0
#define MIB2_STATS                      0

//#define LWIP_HTTPD_CUSTOM_FILES				0
#define HTTPD_JJ_DYNAMIC_FSDATA					1	//0/1
#define HTTPD_USE_CUSTOM_FSDATA					1

#endif

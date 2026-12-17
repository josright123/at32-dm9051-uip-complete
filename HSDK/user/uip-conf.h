/*
 * uip-conf.h — uIP 專案設定（AT32F413 + hello-world + webserver）
 *
 * 兩個 TCP 服務同時跑：
 *   port 80   webserver   (apps/webserver, httpd_init)
 *   port 1000 hello-world (apps/hello-world, hello_world_init)
 * uIP 只有一個 UIP_APPCALL，所以指向 user/app_dispatch.c 的
 * app_dispatch()，再依本地 port 分派；appstate 用 union 合併兩者。
 *
 * 注意 include 順序：任何 .c 要用 app header（hello-world.h / httpd.h）時，
 * 必須先 include "uip.h"，否則循環 include 會讓 union 成員變成
 * incomplete type（error #70）。
 */
#ifndef __UIP_CONF_H__
#define __UIP_CONF_H__

#include <stdint.h>

#define HTTP_SERVER_SUPPORT

typedef uint8_t  u8_t;
typedef uint16_t u16_t;
typedef unsigned short uip_stats_t;

/* 瀏覽器會同時開多條連線，連線數由 4 提高到 8（每條 appstate 約 160 bytes，
   AT32F413RCT7 的 32 KB SRAM 還很充裕）。listen port 只用 80 與 1000 兩個。 */
#define UIP_CONF_MAX_CONNECTIONS 8
#define UIP_CONF_MAX_LISTENPORTS 4
#define UIP_CONF_BUFFER_SIZE     1500
#define UIP_CONF_BYTE_ORDER      UIP_LITTLE_ENDIAN
#define UIP_CONF_LOGGING         0
#define UIP_CONF_UDP             0
#define UIP_CONF_UDP_CHECKSUMS   1
/* httpd-cgi.c 的 net-stats 會引用 uip_stat，必須開啟統計才連結得過，
   stats.shtml 頁面也靠它顯示數字。 */
#define UIP_CONF_STATISTICS      1

/* 先宣告 appstate 由本檔定義、UIP_APPCALL 由分派層提供，
   再 include 兩個 app 的 header，它們就不會重複 typedef / 定義 UIP_APPCALL。 */
#define UIP_APPSTATE_DEFINED_IN_CONF 1
#define UIP_APPCALL app_dispatch

#include "hello-world.h"   /* struct hello_world_state, hello_world_init/appcall */
#include "webserver.h"     /* struct httpd_state (via httpd.h), httpd_init/appcall */

typedef union {
    struct hello_world_state hello;
    struct httpd_state       httpd;
} uip_tcp_appstate_t;

void app_dispatch(void);   /* user/app_dispatch.c */

#endif /* __UIP_CONF_H__ */

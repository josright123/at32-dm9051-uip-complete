/*
 * app_dispatch.c — uIP 單一 UIP_APPCALL 的分派層
 *
 * uIP 只有一個 UIP_APPCALL 入口。本專案同時跑兩個 TCP 服務：
 *   port 80   -> webserver (httpd_appcall)
 *   port 1000 -> hello-world (hello_world_appcall)
 * 依連線的本地 port (uip_conn->lport，network byte order) 分派。
 * 每條連線的 appstate 是 uip-conf.h 定義的 union，大小取兩者較大者，
 * 所以兩種服務的狀態都放得下，互不干擾（不同連線各自一份）。
 */
#include "uip.h"
#include "hello-world.h"
#include "httpd.h"

void app_dispatch(void)
{
    if (uip_conn->lport == HTONS(80)) {
        httpd_appcall();
    } else if (uip_conn->lport == HTONS(1000)) {
        hello_world_appcall();
    } else {
        uip_abort();
    }
}

/**
 * @file dm9051_config.h
 * @brief DM9051 SDK 驅動層配置檔
 *
 * 用於配置 DM9051 驅動相關的參數，包含 MAC 位址、
 * 緩衝區大小等全域設定。
 */
#ifndef _DM9051_CONFIG_H_
#define _DM9051_CONFIG_H_

/*-----------------------------------------------------------------------
 * MAC Address Configuration
 * 預設 MAC 位址，可依照實際需求修改
 *----------------------------------------------------------------------*/
#define DM9051_MAC_ADDR0    0x00
#define DM9051_MAC_ADDR1    0x60
#define DM9051_MAC_ADDR2    0x6E
#define DM9051_MAC_ADDR3    0x00
#define DM9051_MAC_ADDR4    0x00
#define DM9051_MAC_ADDR5    0x01

/*-----------------------------------------------------------------------
 * Buffer Configuration
 * DM9051 內部 SRAM 為 16KB (地址 0x0000 ~ 0x3FFF)
 *----------------------------------------------------------------------*/
#define DM9051_PKT_MAX_SIZE     1536    /* 單一封包最大長度 (含 CRC) */
#define DM9051_TX_BUF_SIZE      1536
#define DM9051_RX_BUF_SIZE      1536

/*-----------------------------------------------------------------------
 * Retry / Timeout Configuration
 *----------------------------------------------------------------------*/
#define DM9051_RESET_TIMEOUT_MS     100     /* 軟復位等待逾時 (ms) */
#define DM9051_PHY_TIMEOUT_MS       3000    /* PHY 自動協商逾時 (ms) */
#define DM9051_LINK_RETRY_COUNT     10      /* 連結偵測重試次數 */

/*-----------------------------------------------------------------------
 * Debug Configuration
 *----------------------------------------------------------------------*/
/* #define DM9051_DEBUG_ENABLE */            /* 啟用除錯輸出 */
/* #define DM9051_DEBUG_DUMP_PKT */          /* 啟用封包 Hex Dump */

#endif /* _DM9051_CONFIG_H_ */

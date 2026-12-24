/**
 * @file net_config.h
 * @brief DM9051 SDK 網路配置檔
 *
 * 目前主線只保留 uIP。
 */
#ifndef _NET_CONFIG_H_
#define _NET_CONFIG_H_

/*-----------------------------------------------------------------------
 * TCP/IP Stack Selection  (協議棧選擇)
 * 主線固定為 uIP。
 *----------------------------------------------------------------------*/
#define STACK_UIP       2
#ifndef ACTIVE_STACK
#define ACTIVE_STACK    STACK_UIP
#endif

/*-----------------------------------------------------------------------
 * Target MCU Selection  (目標 MCU 選擇)
 * 定義 ACTIVE_MCU 為以下其中之一：
 *----------------------------------------------------------------------*/
#define MCU_MH2030      1
#define MCU_MH2203      2
#define MCU_F403A       3
#define MCU_F413        4

//#ifndef ACTIVE_MCU
//#define ACTIVE_MCU      MCU_MH2203     /* ← 在此切換目標硬體 */
//#endif

/*-----------------------------------------------------------------------
 * Convenience Macros  (便利巨集)
 *----------------------------------------------------------------------*/
#ifndef USE_UIP
#define USE_UIP         1
#endif

#endif /* _NET_CONFIG_H_ */

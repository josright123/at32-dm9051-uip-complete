/*
 * at32f413_conf.h — BSP 模組設定（只開本專案用到的 CRM/GPIO/SPI/MISC/USART）
 * 依 Artery AT32F413 Firmware Library V2.1.8 template 精簡。
 */
#ifndef __AT32F413_CONF_H
#define __AT32F413_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

#if !defined HEXT_VALUE
#define HEXT_VALUE            ((uint32_t)8000000)
#endif
#define HEXT_STARTUP_TIMEOUT  ((uint16_t)0x3000)
#define HICK_VALUE            ((uint32_t)8000000)
#define LEXT_VALUE            ((uint32_t)32768)

#define CRM_MODULE_ENABLED
#define GPIO_MODULE_ENABLED
#define SPI_MODULE_ENABLED
#define MISC_MODULE_ENABLED
#define USART_MODULE_ENABLED

#ifdef CRM_MODULE_ENABLED
#include "at32f413_crm.h"
#endif
#ifdef GPIO_MODULE_ENABLED
#include "at32f413_gpio.h"
#endif
#ifdef SPI_MODULE_ENABLED
#include "at32f413_spi.h"
#endif
#ifdef MISC_MODULE_ENABLED
#include "at32f413_misc.h"
#endif
#ifdef USART_MODULE_ENABLED
#include "at32f413_usart.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* __AT32F413_CONF_H */

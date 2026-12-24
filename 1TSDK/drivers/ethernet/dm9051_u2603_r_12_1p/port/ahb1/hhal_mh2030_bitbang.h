#ifndef HAL_SPI_CUSTOMIZATION_H
#define HAL_SPI_CUSTOMIZATION_H

#include "mh20xx.h"

/* -----------------------------------------------------------------------
 * Delay abstraction — implemented in hal_dly_customization.c
 * To port: replace hal_dly_customization.c only.
 * ----------------------------------------------------------------------- */

//void hal_delay_init(void);
//void hal_delay_ms(uint32_t ms);

/**
 * @brief GPIO port and pin structure for AT32F413
 */
struct gpio_t {
	GPIO_TypeDef *port;
	uint32_t pin;
};

/*
 * MCU-specific SPI bit-bang customization layer.
 *
 * Pin assignment (MH2203):
 *   PB3 : SCK
 *   PB4 : MISO
 *   PB5 : MOSI
 *   PA15: CS  (NSS)
 *   PF7 : RST (DM9051 hardware reset)
 *
 * To port to another MCU, replace hhal_mh2203_bitbang.c only.
 */

/* --- GPIO direct register access (Cortex-M0: no bit-band support) -------- */
/* NOTE: Cortex-M0 does NOT implement bit-band addressing (0x42000000+).     *
 *       Use BSRR/BRR for atomic set/clear and IDR for input reads instead.  */

/* Write: PXout(n, v) — set pin n of port X to value v (0 or 1) */
#define PAout(n, v)  do { if (v) GPIOA->BSRR = (1U<<(n)); \
                          else   GPIOA->BRR  = (1U<<(n)); } while(0)
#define PBout(n, v)  do { if (v) GPIOB->BSRR = (1U<<(n)); \
                          else   GPIOB->BRR  = (1U<<(n)); } while(0)
#define PCout(n, v)  do { if (v) GPIOC->BSRR = (1U<<(n)); \
                          else   GPIOC->BRR  = (1U<<(n)); } while(0)
#define PDout(n, v)  do { if (v) GPIOD->BSRR = (1U<<(n)); \
                          else   GPIOD->BRR  = (1U<<(n)); } while(0)
#define PEout(n, v)  do { if (v) GPIOE->BSRR = (1U<<(n)); \
                          else   GPIOE->BRR  = (1U<<(n)); } while(0)
#define PFout(n, v)  do { if (v) GPIOF->BSRR = (1U<<(n)); \
                          else   GPIOF->BRR  = (1U<<(n)); } while(0)
#define PGout(n, v)  do { if (v) GPIOG->BSRR = (1U<<(n)); \
                          else   GPIOG->BRR  = (1U<<(n)); } while(0)

/* Read: PXin(n) — returns 0 or 1 */
#define PAin(n)      (((GPIOA->IDR) >> (n)) & 1U)
#define PBin(n)      (((GPIOB->IDR) >> (n)) & 1U)
#define PCin(n)      (((GPIOC->IDR) >> (n)) & 1U)
#define PDin(n)      (((GPIOD->IDR) >> (n)) & 1U)
#define PEin(n)      (((GPIOE->IDR) >> (n)) & 1U)
#define PFin(n)      (((GPIOF->IDR) >> (n)) & 1U)
#define PGin(n)      (((GPIOG->IDR) >> (n)) & 1U)

/* --- CS pin (PA15) ------------------------------------------------------- */
#define PA15_CS_LOW   (GPIOA->BRR  = (1U << 15))
#define PA15_CS_HIGH  (GPIOA->BSRR = (1U << 15))

#endif /* HAL_SPI_CUSTOMIZATION_H */

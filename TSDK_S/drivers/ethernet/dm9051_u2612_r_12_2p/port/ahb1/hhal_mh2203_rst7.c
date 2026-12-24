#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#include "mh22xx.h"

/* Board pin selection: RST on PF7 (project preprocessor may override) */
#ifndef DM9051_RST_GPIO_PORT
#define DM9051_RST_GPIO_PORT	GPIOF
#endif
#ifndef DM9051_RST_GPIO_PIN
#define DM9051_RST_GPIO_PIN	GPIO_Pin_7
#endif
#ifndef DM9051_RST_GPIO_CLK
#define DM9051_RST_GPIO_CLK	RCC_APB2Periph_GPIOF
#endif

void hhal_rst_initialize(void)
{
	GPIO_InitTypeDef gpio_init_struct;

	RCC_APB2PeriphClockCmd(DM9051_RST_GPIO_CLK, ENABLE);

	gpio_init_struct.GPIO_Pin = DM9051_RST_GPIO_PIN;
	gpio_init_struct.GPIO_Mode = GPIO_Mode_Out_PP;
	gpio_init_struct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DM9051_RST_GPIO_PORT, &gpio_init_struct);
}

void hhal_rst_lo(void)
{
	GPIO_ResetBits(DM9051_RST_GPIO_PORT, DM9051_RST_GPIO_PIN);
}

void hhal_rst_hi(void)
{
	GPIO_SetBits(DM9051_RST_GPIO_PORT, DM9051_RST_GPIO_PIN);
}

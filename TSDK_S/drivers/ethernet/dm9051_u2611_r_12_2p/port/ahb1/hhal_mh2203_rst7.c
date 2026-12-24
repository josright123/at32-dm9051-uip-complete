#include "../../core/dm9051_hal.h"
#include "../dm9051_port.h"
#include "mh22xx.h"

#define RST7_PIN	GPIO_Pin_7

void hhal_rst_initialize(void)
{
	GPIO_InitTypeDef gpio_init_struct;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF, ENABLE);

	gpio_init_struct.GPIO_Pin = RST7_PIN;
	gpio_init_struct.GPIO_Mode = GPIO_Mode_Out_PP;
	gpio_init_struct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOF, &gpio_init_struct);
	//.GPIO_SetBits(GPIOF, RST7_PIN);
}

void hhal_rst_lo(void)
{
	GPIO_ResetBits(GPIOF, RST7_PIN);
}

void hhal_rst_hi(void)
{
	GPIO_SetBits(GPIOF, RST7_PIN);
}

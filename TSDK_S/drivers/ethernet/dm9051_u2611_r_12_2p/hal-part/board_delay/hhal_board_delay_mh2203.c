#include "mh22xx.h" //.#include "delay.h"

//#if APP_MCU_HW_DELAY
//#endif
static uint8_t  UsNumber=0;							   
static uint16_t MsNumber=0;		

void hhal_hw_delay_init(void)
{
	RCC_ClocksTypeDef clocks;
	
	RCC_GetClocksFreq(&clocks);
	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);	
	UsNumber=clocks.SYSCLK_Frequency/8000000;				
	MsNumber=(u16)UsNumber*1000;						
}								    

    								   
void hhal_hw_delay_us(uint32_t nus)
{		
	u32 temp;	    	 
	SysTick->LOAD=nus*UsNumber; 						 
	SysTick->VAL=0x00;        					
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk ;	
	do
	{
		temp=SysTick->CTRL;
	}while((temp&0x01)&&!(temp&(1<<16)));		
	SysTick->CTRL&=~SysTick_CTRL_ENABLE_Msk;	
	SysTick->VAL =0X00;      					
}

void hhal_hw_delay_ms(uint16_t nms)
{	 		  	  
	u32 temp;		   
	SysTick->LOAD=(u32)nms*MsNumber;				
	SysTick->VAL =0x00;							
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk ;	
	do
	{
		temp=SysTick->CTRL;
	}while((temp&0x01)&&!(temp&(1<<16)));		
	SysTick->CTRL&=~SysTick_CTRL_ENABLE_Msk;	
	SysTick->VAL =0X00;       					
} 

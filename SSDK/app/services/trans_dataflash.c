#include "stdio.h"
#include "developer_conf.h"
#include "atcommand.h"
#include "trans_level2.h"
#include "dataflash.h"
#include "dataflashdrv.h"
#include "hal_system.h"

uint32_t u32Addr2_d[2]; // 2 DWORDs used!

int AT_Pass_Custom_Mode(void)
{
	if(at_type.rst_count < 200){
		//=Write_AT_DataFlash();	//init
		Copy_AT_Type_to_Show();
		event_write_active_data(); //Write_AT_Show_DataFlash
	}

	if(at_type.rst_count >= 200)
	{
		atm_print("Erase FullChip\n");
		return 0;
	}

	return 1;
}

void Copy_AT_Type_to_Show(void)
{
		at_show = at_type;
		eeprom_show = eeprom_type;
}

#if 0
/**
* @brief  These functions handles Read AT DATA for Flash request. ... etc.
* @param  None
* @retval None
*/
void Get_default_atcmd_restore(void)
{
}
#endif //0

void Set_Read_AT_u32Addr2_data(uint32_t rdAddr2, uint32_t u32Data)
{
	u32Addr2_d[(rdAddr2 - StartAddress2) >> 2] = u32Data;
}

uint32_t Get_Read_AT_u32Addr2_data(uint32_t rdAddr2)
{
	return u32Addr2_d[(rdAddr2 - StartAddress2) >> 2]; //uint32_t u32Data;
}

void Display_Page2_Param_J(uint8_t n)
{
	uint8_t i;
	atm_print(".rdFlash [LEGACY][CTAddress2]\r\n");
	for(i = 0; i < n ; i ++){
		display_flash_data_Address2(StartAddress2 + (i << 2), u32Addr2_d[i]);
		if (i == 1) {
			atm_print("[BY.load_show_at_active_data] check license is %s\r\n",
				u32Addr2_d[i] ? "has valid license" : "none license");
		}
	}
}

#if 1
uint32_t Read_AT_Data_Address2(uint32_t rdAddr, uint32_t *p32Addr)
{
	uint32_t u32Data = *((volatile uint32_t *)rdAddr);
	//_Set_Read_AT_u32Addr2_data(*p32Addr, u32Data);
	//*p32Addr += 4;
	return u32Data;
}

void Show_AT_Page1_pattern_data(uint32_t rPage1dAddr)
{
	//display_flash_data((StartAddress + 0), TEST_PATTERN); //Show_AT_uPage1_data(StartAddress2);
	atm_print(". [%s] rdFlash %x [TestPattern]: \t %x\r\n",
		PROJECT_MCU_NAME, rPage1dAddr, TEST_PATTERN); //StartAddress, or StartAddress + DW41
}

void Show_AT_uPage2_data(uint32_t rPage2dAddr)
{
	atm_print(". [%s] rdFlash %x [CTAddress2]: \t %X\r\n",
		PROJECT_MCU_NAME, rPage2dAddr, Get_Read_AT_u32Addr2_data(rPage2dAddr)); //_u32Addr2_d[0]
}

void Show_AT_Page2_count_data(void)
{
	Show_AT_uPage2_data(StartAddress2);
}

void Show_AT_Page2_license_data(void)
{
	Show_AT_uPage2_data(StartAddress2 + 4);
	atm_print("  [CTAddress2] %s flag\r\n",
		Get_Read_AT_u32Addr2_data(StartAddress2 + 4) ? "has offered license" : "none license");
}
#endif

/* Process the license permission
 */
uint8_t is_new_offer_flag(void) {
	uint32_t u32Addr; //No-used
	uint32_t u32Data = Read_AT_Data_Address2(StartAddress2 + 4, &u32Addr); //0
	Set_Read_AT_u32Addr2_data(StartAddress2 + 4, u32Data);
	if (Get_Read_AT_u32Addr2_data(StartAddress2 + 4)) {
//		atm_print("[CTAddress2] check license is found\r\n");
		return 1;
	} else {
//		atm_print("[CTAddress2] check license is none license\r\n");
		return 0;
	}
}
uint8_t get_new_offer_flag(void) {
	uint8_t res = is_new_offer_flag();

	//uint32_t u32Addr; //No-used
	//uint32_t u32Data;
	//u32Data = Read_AT_Data_Address2(StartAddress2 + 4, &u32Addr); //0
	//Set_Read_AT_u32Addr2_data(StartAddress2 + 4, u32Data);

	Show_AT_Page2_license_data();
	
	//if (Get_Read_AT_u32Addr2_data(StartAddress2 + 4)) {
	//	return 1;
	//} else {
	//	return 0;
	//}
	return res;
}

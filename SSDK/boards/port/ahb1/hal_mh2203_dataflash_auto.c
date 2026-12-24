#include "developer_conf.h"
#include "stdio.h"
#include "mh22xx_flash.h"
#include "trans_level.h"

#define flash_start_erase_sector		hal_flash_erase_unit
#define flash_finiah_commit				hal_flash_lock
#define flash_program_word				hal_flash_program_word
#define flash_erase_complete			hal_flash_erase_complete
#define flash_check_write_a_word		hal_flash_update_word_pair

FLASH_Status FLASHStatus = FLASH_COMPLETE;

/* savep
 */
void flash_start_erase_sector(uint32_t sect_addr)
{
    FLASH_Unlock();
	FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
	FLASHStatus = FLASH_ErasePage(sect_addr);
}

uint8_t flash_erase_complete(void)
{
	return FLASHStatus == FLASH_COMPLETE ? 1 : 0;
}

uint32_t flash_program_word(uint32_t u32Addr, uint32_t u32Data)
{
		FLASHStatus = 
		  FLASH_ProgramWord(u32Addr, u32Data);
		return u32Addr + 4;
}

void flash_finiah_commit(void)
{
    FLASH_Lock();
}

/* save [CTAddress2]
 */
void flash_check_write_a_word(uint32_t erase, uint32_t sect_addr, uint32_t wrdAddr, uint32_t next_data)
{
#if 1
	/* before writing checking while init call this function!
	 */
	get_new_offer_flag();
#endif

	//uint32_t sect_addr = wrdAddr;
	if (erase) {
		//=flash_start_erase_sector(sect_addr);
		FLASH_Unlock();
		FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
		FLASHStatus = FLASH_ErasePage(sect_addr);

		if(flash_erase_complete()){
			/* both CTAddress2, CTAddress2 + 4 are write-back, with the current-change write,.
			 */
			if (wrdAddr == (sect_addr + 4)) {
				FLASHStatus = FLASH_ProgramWord(sect_addr, Get_Read_AT_u32Addr2_data(sect_addr));
			}
			FLASHStatus = FLASH_ProgramWord(wrdAddr, next_data);
			if (wrdAddr == sect_addr) {
				FLASHStatus = FLASH_ProgramWord(sect_addr + 4, Get_Read_AT_u32Addr2_data(sect_addr + 4));
			}
		}
		flash_finiah_commit();
	} else {
		FLASH_Unlock();
		FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
		
		/* both CTAddress2, CTAddress2 + 4 are write-back, with the current-change write,.
		 */
		if (wrdAddr == (sect_addr + 4)) {
			FLASHStatus = FLASH_ProgramWord(sect_addr, Get_Read_AT_u32Addr2_data(sect_addr));
		}
		FLASHStatus = FLASH_ProgramWord(wrdAddr, next_data);
		if (wrdAddr == sect_addr) {
			FLASHStatus = FLASH_ProgramWord(sect_addr + 4, Get_Read_AT_u32Addr2_data(sect_addr + 4));
		}
		
		flash_finiah_commit();
	}

//#if SDK_BUILD_ACTIVE_MCU == MCU_MH2203	
//		FLASH_Unlock();
//		FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
//#endif
//#if SDK_BUILD_ACTIVE_MCU == MCU_F403A
//		flash_unlock();
//		flash_flag_clear(FLASH_ODF_FLAG | FLASH_PRGMERR_FLAG | FLASH_EPPERR_FLAG);
//#endif

//		if (need_erase) {
//			//u32Addr = StartAddress;
//#if SDK_BUILD_ACTIVE_MCU == MCU_MH2203
//			FLASHStatus = FLASH_ErasePage(rdAddr);
//#endif
//#if SDK_BUILD_ACTIVE_MCU == MCU_F403A
//			FLASHStatus = flash_sector_erase(rdAddr);
//#endif
//			if(FLASHStatus != FLASH_COMPLETE)
//				atm_print(".erFlash [Address2] status=%u erase=%u\r\n", FLASHStatus, need_erase ? 1 : 0);
//				
//			if(FLASHStatus == FLASH_COMPLETE){
//#if SDK_BUILD_ACTIVE_MCU == MCU_MH2203
//				FLASHStatus = FLASH_ProgramWord(rdAddr, next_data); //of 'Write_AT_Data(StartAddress2, next_data);'
//#endif
//#if SDK_BUILD_ACTIVE_MCU == MCU_F403A
//				FLASHStatus = flash_word_program(rdAddr, next_data);
//#endif
//				if(FLASHStatus != FLASH_COMPLETE)
//					atm_print(".wrFlash [Address2] status=%u erase=%u\r\n", FLASHStatus, need_erase ? 1 : 0);
//			}
//		} else {
//#if SDK_BUILD_ACTIVE_MCU == MCU_MH2203
//			FLASHStatus = FLASH_ProgramWord(rdAddr, next_data);
//#endif
//#if SDK_BUILD_ACTIVE_MCU == MCU_F403A
//			FLASHStatus = flash_word_program(rdAddr, next_data);
//#endif
//			//flash_word_program(StartAddress2, next_data);
//			if(FLASHStatus != FLASH_COMPLETE)
//				atm_print(".wrFlash [Address2] status=%u erase=%u\r\n", FLASHStatus, need_erase ? 1 : 0);
//		}
//#if SDK_BUILD_ACTIVE_MCU == MCU_MH2203
//		FLASH_Lock();
//#endif
//#if SDK_BUILD_ACTIVE_MCU == MCU_F403A
//		flash_lock();
//#endif
}

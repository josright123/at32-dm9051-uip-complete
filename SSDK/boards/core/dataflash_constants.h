#ifndef __DATAFLASH_API_H__
#define __DATAFLASH_API_H__

void hal_flash_erase_unit(uint32_t sect_addr);
void hal_flash_lock(void);
uint32_t hal_flash_program_word(uint32_t u32Addr, uint32_t u32Data);
uint8_t hal_flash_erase_complete(void);
void hal_flash_update_word_pair(uint32_t erase, uint32_t sect_addr, uint32_t wrdAddr, uint32_t next_data);

#endif //__DATAFLASH_API_H__

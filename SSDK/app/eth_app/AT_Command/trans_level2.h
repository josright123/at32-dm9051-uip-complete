/*
 * Header file: trans_level2.h
 * Created 20240628 Joseph
 */
#ifndef __TRANS_LEVEL2_H__
#define __TRANS_LEVEL2_H

/* Private but updated define ------------------------------------------------------------*/

/* Logs dataflash
 */
#define TL_FLASH_NOT_WRITE_DBG

/* Logs controls (Release could accept)
 */
#define COMMAND_MODE_ECHO_MODE	1 /* Release version is esential for direct user's active interface, Connect f403a_u2 CAN be disable */
#define RX_MACHINE_MSG					1 //0

/* Logs controls (Release should disable)
 * While test with teraTerm, You need this echo
 * While release as real application, You need not this echo
 */
#define DATA_MODE_ECHO_MODE	1 /* Release should be disable */

//Example Size: Flash page sizes in microcontrollers can vary but are often in the range of 1 KB to 4 KB. 
//				For example, some STM32 microcontrollers (related to AT32 series) 
//				have a flash page size of 2 KB.

#undef StartAddress
#undef EndAddress
#define StartAddress	((uint32_t)0x08020000 - (1024 * 2))
#define EndAddress		((uint32_t)0x08020000)

#if 1
//#define FLASH_BANK2_END_ADDR             ((uint32_t)0x080FFFFF) /*!< flash end address of bank2 */
//#define FLASH_BANK2_START_ADDR           ((uint32_t)0x08080000) /*!< flash start address of bank2 */
//#define FLASH_BANK1_END_ADDR             ((uint32_t)0x0807FFFF) /*!< flash end address of bank1 */
//#define FLASH_BANK1_START_ADDR           ((uint32_t)0x08000000) /*!< flash start address of bank1 */
//
//#define FLASH_SPIM_START_ADDR            ((uint32_t)0x08400000) /*!< flash start address of spim */
//#define FLASH_BANK1_START_ADDR           ((uint32_t)0x08000000) /*!< flash start address of bank1 */

//#define StartAddress2  ((uint32_t)0x08020000 - (1024 * 4))
#define StartAddress2	((uint32_t)0x08020000 - (1024 * 4))
//#define StartAddress2  ((uint32_t)(FLASH_BANK1_END_ADDR + 1) - (1024 * 4))
//#define StartAddress2  ((uint32_t)(FLASH_BANK2_END_ADDR + 1) - (1024 * 4))
#endif

void display_flash_data(uint32_t addr, uint32_t data);
void display_flash_data_Address2(uint32_t addr, uint32_t data);

#endif //__TRANS_LEVEL2_H__

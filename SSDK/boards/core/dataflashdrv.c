#include "stdio.h"
#include <string.h>
#include "board_def.h"
#include "developer_conf.h"
//#include "dataflash.h"
#include "trans_level2.h"
#include "atcommand.h"
#include "dm9051_constants.h"
#include "dataflash_constants.h"
#include "dataflash.h"
#include "dataflashdrv.h"

uint32_t u32DataFlash[TL_TOTAL_COUNT]; //used[41 plus 1]
uint8_t model_sel; //Active Trans Model
extern struct uip_eth_addr uip_ethaddr;

static uint8_t init_at_model(void);
static uint8_t load_at_model(int8_t load_type);
static void load_quiet_at_active_data(void);
static uint8_t detect_load_at_dataflash(void);
static uint8_t Read_AT_Show_DataFlash_Quiet(void);
static uint8_t Read_AT_Pattern(void);
static void load_show_at_active_data(uint8_t show_active);
static void Write_AT_Show_DataFlash_MODEL_J(void);
static void Write_AT_Show_DataFlash_MODEL_Y(void);
static void set_to_legacy(void);
static void set_to_new(void);
static void set_to_const_define(void);
static uint8_t Read_AT_Pat_Address(uint32_t *pat32Addr);
static uint32_t Write_AT_Data(uint32_t u32Addr, uint32_t u32Data);
static uint8_t Read_AT_Checksum(void);

extern void unpack_buff_to_show(uint8_t activeDataFirst);
extern void Show_AT_Page1_pattern_data(uint32_t rPage1dAddr);
extern uint16_t show_at_active_data(void);
extern uint16_t explore_at_active_data(void);

static void write_at_model(void);
static uint32_t Write_Active_Data(uint32_t start32Addr);

//extern void Display_AT_Params(void);
//static void Testing_AT_Page2(void);
extern void Testing_AT_Page20(void);

extern void Set_Read_AT_u32Addr2_data(uint32_t rdAddr2, uint32_t u32Data);
extern void Display_AT_Params_J(uint8_t n);
extern void Display_AT_Params_Y(uint8_t n);

/* Note: When in web-page save
 */
static void write_at_model(void)
{
	if (model_sel) {
		Write_AT_Show_DataFlash_MODEL_J();
	} else {
		Write_AT_Show_DataFlash_MODEL_Y();
	}
}

/* To be "event_write_active_data()" is good!
 */
void event_write_active_data(void)
{
	write_at_model();
}

void event_show_active_data(void)
{
	atm_print("\r\n");
	load_at_active_data(); //get_dumps_dataflash(1); //show_dumps_page();
	show_at_active_data();
}

void event_expllore_active_data(void)
{
	atm_print("\r\n");
	load_at_active_data(); //get_dumps_dataflash(1); //show_dumps_page();
	explore_at_active_data();
}

void set_new_offer_flag(void) {
	uint32_t need_erase = 1;
	hal_flash_update_word_pair(need_erase, StartAddress2, StartAddress2 + 4, 1);
	atm_print("[CTAddress2] offer license\r\n");
}
void clear_new_offer_flag(void) { //...

	uint32_t need_erase = 1;
	hal_flash_update_word_pair(need_erase, StartAddress2, StartAddress2 + 4, 0);
	atm_print("[CTAddress2] exhaust current license, clear license dword.\r\n");
}

/* Note: EVENT_BOOT_LOAD, detect && load active data, first 
 *       init check and determine the active model 
 */
/* Note: EVENT_LOGGING_LOAD, when in boot or in savep
 *       after write dataflash, "Read active data" and display (Read_AT_Show_DataFlash)
 */
/* Note: EVENT_SILENCE_LOAD, showp "Read active data" and display (Read_AT_Show_DataFlash)
 */
/* return: 0 or 2 */
uint8_t event_load_active_data(uint8_t ldtype)
{
	switch (ldtype) {
		case EVENT_BOOT_LOAD: //BOOT LOAD
			//atm_print("\r\n");
			atm_print("\r\n");
			return init_at_model();
		case EVENT_LOGGING_LOAD: //LOGGING LOAD
			return detect_load_at_dataflash();
		case EVENT_SILENCE_LOAD: //SILENCE LOAD
			return Read_AT_Show_DataFlash_Quiet();
	}
	return 2;
}

static uint8_t init_at_model(void)
{
	if (load_at_model(LOAD_MODEL_LEGAVY) == 0)
		return 0;
	if (load_at_model(LOAD_MODEL_NEW) == 0)
		return 0;
	return load_at_model(LOAD_MODEL_CONST_DEFINE);
}

/* Note: detect && load active data, first 
 * return: 0 succeed, 2 fail
 */
uint8_t load_at_model(int8_t load_type)
{
	switch(load_type) {
		case LOAD_MODEL_LEGAVY:
			if (Read_AT_Pattern() == 0) {
				set_to_legacy();
				Show_AT_Page1_pattern_data(StartAddress); //display_flash_data((StartAddress + 0), TEST_PATTERN);
				//atm_print("\r\n");
				load_show_at_active_data(0); //...
				return 0;
			}
			break;
		case LOAD_MODEL_NEW:
			if (*(volatile uint32_t *)(StartAddress + DATAFLASH_MAGIC_OFFSET) == TEST_PATTERN) {
				if (Read_AT_Checksum() == 0) {	
					set_to_new();
					Show_AT_Page1_pattern_data(StartAddress + DATAFLASH_MAGIC_OFFSET); //display_flash_data((StartAddress + DATAFLASH_MAGIC_OFFSET), TEST_PATTERN); //.flash 801f800,  0, 55aa55aa
					load_show_at_active_data(0);
					return 0;
				}
			}
			break;
		case LOAD_MODEL_CONST_DEFINE:
			set_to_const_define(); //by macro definition
			
//			return load_at_model(LOAD_ON_MODEL_DEBUG);
//			[Let it only pass to below case: LOAD_ON_MODEL_DEBUG]			
		
			//if (detect_at_succeed_debug()) { //return detect_load_debug(); //detect_load_at_dataflash();
			//	load_show_at_active_data();
			//	return 0;
			//}
			//break;
//			[Let it only pass to below case: LOAD_ON_MODEL_DEBUG]	
		
		case LOAD_ON_MODEL_DEBUG:
//			if (detect_at_succeed_debug()) {
//				load_show_at_active_data();
//				return 0;
//			}
			if (model_sel) {
				if (Read_AT_Pattern() == 0) {
					load_show_at_active_data(1); //succeed
					return 0;
				}
			} else {
				uint32_t pat = *(volatile uint32_t *)(StartAddress + DATAFLASH_MAGIC_OFFSET);
				if (pat == TEST_PATTERN) {
					atm_print("+$ Detect %x equ defined %x, succeed\r\n", pat, TEST_PATTERN);
					if (Read_AT_Checksum() == 0) {
						load_show_at_active_data(1); //succeed
						return 0;
					}
					atm_print("+$ Detect checksum fail!\r\n");
				}
				atm_print("+$ Detect %x neq defined %x, fail!!\r\n", pat, TEST_PATTERN);
			}
			break;
		case LOAD_ON_MODEL_QUIET:
			if (model_sel) {
				if (Read_AT_Pattern() == 0) {
					load_show_at_active_data(1); //succeed
					return 0;
				}
			} else {
				uint32_t pat = *(volatile uint32_t *)(StartAddress + DATAFLASH_MAGIC_OFFSET);
				if (pat == TEST_PATTERN) {
					if (Read_AT_Checksum() == 0) {
						load_quiet_at_active_data(); //succeed
						return 0;
					}
				}
			}
			break;
	}
	return 2; //fail
}

static uint8_t detect_load_at_dataflash(void) //uint8_t Read_AT_DataFlash(void)
{
	return load_at_model(LOAD_ON_MODEL_DEBUG); //detect_load_debug();
}

static uint8_t Read_AT_Show_DataFlash_Quiet(void)
{
	return load_at_model(LOAD_ON_MODEL_QUIET); //detect_load_quiet();
}

uint8_t Read_AT_Pattern(void)
{
	return Read_AT_Pat_Address((uint32_t *)StartAddress);
}

uint8_t get_dataflash_model(void)
{
	return model_sel;
}

static void set_to_legacy(void)
{
	model_sel = 1; //succeed J
	atm_print(". [%s] LEGACY Dataflash Model Found\r\n", PROJECT_MCU_NAME);
}
static void set_to_new(void)
{
	model_sel = 0; //succeed Y
//.	atm_print(". [%s] NEW Type Dataflash Model Found\r\n", PROJECT_MCU_NAME);
}
static void set_to_const_define(void)
{
	model_sel = (DL_MODEL_MAKE == DL_MODEL_J2) ? 1 : 0;
	atm_print(". [%s] CONST DEFINE to %s Daraflash Model\r\n", 
		PROJECT_MCU_NAME, (DL_MODEL_MAKE == DL_MODEL_J2) ? "Legancy" : "New Type");
}

static uint32_t Write_AT_Data(uint32_t u32Addr, uint32_t u32Data)
{
		u32DataFlash[(u32Addr- StartAddress) >> 2] = u32Data;
		return hal_flash_program_word(u32Addr, u32Data); //Add four insided (+4)
}

static uint8_t Read_AT_Pat_Address(uint32_t *pat32Addr)
{
		uint32_t u32Data = *pat32Addr;
		if(u32Data != TEST_PATTERN) {
			return 2;
		}
		return 0;
}

static uint8_t Read_AT_Checksum(void)
{
	return 0;
}

/* Quiet (no-log) counterpart to load_show_at_active_data().
 * Used by LOAD_ON_MODEL_QUIET (EVENT_SILENCE_LOAD) which may run before
 * UART is initialised; any atm_print() would stall on USART_FLAG_TC.
 */
void load_quiet_at_active_data(void)
{
	/* Deserialise u32DataFlash[] -> at_show / eeprom_show, then bump ee_lastport.
	 * activeDataFirst: 0 = J-model (pattern at word[0], data word[1..40]),
	 *                  1 = Y-model (data word[0..39], checksum word[40], magic word[41]).
	 */
	load_at_active_data();
	unpack_buff_to_show(model_sel ? 0 : 1);
	Testing_AT_Page20();
	at_type     = at_show; /* copy to, counter-side to "Copy_AT_Type_to_Show" */
	eeprom_type = eeprom_show;
}

uint16_t load_at_active_data(void) //=Read_to_buff_DataFlash
{
	uint8_t i;
	uint32_t u32Addr;
	uint16_t ulen = 0;
	uint32_t u32Data;
	
	uint32_t *bufDataFlash = u32DataFlash;
	if (model_sel)
	{
	//#if DL_MODEL_MAKE == DL_MODEL_J2
	u32Addr = StartAddress;
	for (i= 0; i < TL_PAT_AND_DATA_COUNT; i++) {
		*bufDataFlash++ = *((uint32_t *)u32Addr); //Read_AT_Data(&u32Addr); //PATTERN, DATAFLASH
		u32Addr += 4;
		ulen += 4;
	}
	
	u32Addr = StartAddress2;
	u32Data = *((uint32_t *)u32Addr); //Read_AT_Data(&u32Addr); //BOOT_COUNT
	*bufDataFlash++ = u32Data;
	
	//[re-save]
	Set_Read_AT_u32Addr2_data(StartAddress2, u32Data); //...
//display_
//display_flash_data_Address2(StartAddress2, u32Data);
	//u32Addr += 4;
	ulen += 4;
	//#endif
	} else {
	//#if DL_MODEL_MAKE == DL_MODEL_Y2
	u32Addr = StartAddress;
	for (i= 0; i < (DATAFLASH_DATA_WORDS); i++) {
		*bufDataFlash++ = *((uint32_t *)u32Addr); //Read_AT_Data(&u32Addr); //DATAFLASH
		u32Addr += 4;
		ulen += 4;
	}
	*bufDataFlash++ = *((uint32_t *)u32Addr); //Read_AT_Data(&u32Addr); //CHECKSUM
	u32Addr += 4;
	ulen += 4;
	*bufDataFlash++ = *((uint32_t *)u32Addr); //Read_AT_Data(&u32Addr); //PATTERN
	//u32Addr += 4;
	ulen += 4;
	//#endif
	}
	return ulen;
}

static void atm_set_line(uint8_t i, uint32_t u32Addr)
{
		uint32_t u32Data;

		i++; //for easy sync to get_line
		switch(i) {
		case 0:
			break;
		case 1: //word(1) - Role mode and DHCP Switch
			if(at_show.dhcpc_mode)
				u32Data = at_show.role | 0x8;
			else
				u32Data = at_show.role & 0x7;
			break;
		case 2: //word(2) - IP Address
			u32Data = (at_show.hostip[1] << 16) + at_show.hostip[0];
			break;
		case 3:
			u32Data = (at_show.hostmask[1] << 16) + at_show.hostmask[0];
			break;
		case 4:
			u32Data = (at_show.hostgw[1] << 16) + at_show.hostgw[0];
			break;
		case 5: //DW ;5 //word(5) - TCP Listen Port
			u32Data = at_show.t_lport;
			break;
		case 6: //word(6) - TCP Client Remote Address
			u32Data = (at_show.tcp_raddr[1] << 16) + at_show.tcp_raddr[0];
			break;
		case 7: //TCP Client Remote Port
			u32Data = at_show.tcp_rport;
			break;
		case 8: //DW ;8 //word(8) - UDP Listen Port
			u32Data = at_show.u_lport;
			break;
		case 9: //word(9) - Static UDP Client Remote Address
			u32Data = (at_show.udp_raddr[1] << 16) + at_show.udp_raddr[0];
			break;
		case 10: //UDP Client Remote Port
			u32Data = at_show.udp_rport;
			break;
		case 11: //11.word(11) - DNS mode
			u32Data = at_show.dns_mode;
			break;
		case 12: //12.word12 - DNS Server IP
			u32Data = (at_show.dns_saddr[1] << 16) + (at_show.dns_saddr[0]);
			break;
		case 13: //13.word1 - DNS Server IP
			u32Data = at_show.dns_srvport;
			break;
		case 14:
		case 15:
		case 16:
		case 17:
		case 18:
		case 19:
		case 20:
		case 21: //DNS Server Name ( x 8 )
			u32Data = 
					(at_show.dns_srvname[((i - 14) << 2) + 3] << 24) + 
					(at_show.dns_srvname[((i - 14) << 2) + 2] << 16) +
					(at_show.dns_srvname[((i - 14) << 2) + 1] << 8) + 
					(at_show.dns_srvname[((i - 14) << 2) + 0]);
			break;
		case 22:
		case 23:
		case 24:
		case 25:
		case 26:
		case 27:
		case 28:
		case 29: //DNS Server Path ( x 8 )
			//at_show.dns_srvpath[((i - 22) << 2) + 0] = (uint8_t)(u32Data);
			//at_show.dns_srvpath[((i - 22) << 2) + 1] = (uint8_t)(u32Data >> 8);
			//at_show.dns_srvpath[((i - 22) << 2) + 2] = (uint8_t)(u32Data >> 16);
			//at_show.dns_srvpath[((i - 22) << 2) + 3] = (uint8_t)(u32Data >> 24);
			u32Data = 
					(at_show.dns_srvpath[((i - 22) << 2) + 3] << 24) + 
					(at_show.dns_srvpath[((i - 22) << 2) + 2] << 16) +
					(at_show.dns_srvpath[((i - 22) << 2) + 1] << 8) + 
					(at_show.dns_srvpath[((i - 22) << 2) + 0]);
			break;
		case 30: //30.word30 - DNS Server Port
			u32Data = (uint16_t)at_show.dns_srvport;
			break;
		case 31: //31.wort31 - keepalive mode
			u32Data = (at_show.keepalive_send_count << 24 ) + (at_show.keepalive_send_period << 16) 
					+ (at_show.keepalive_no_data_period << 8) + (at_show.keepalive_mode);
			break;
		case 32: //32.word32 - Baudrate value
			u32Data = at_show.baudrate;
			break;
		case 33: //33.
			u32Data = (at_show.stop << 16) + (at_show.parity << 8) + (at_show.wordlen);
			break;
		case 34:
			u32Data = (at_show.rst_count << 16) + (at_show.trans_len);
			break;
		case 35: //35.MAC address to DataFlash
			//xxx
			//u32Data = (eeprom_show.macaddr[1] << 24) + (eeprom_show.macaddr[0] << 16);
			u32Data = (uip_ethaddr.addr[1] << 24) + (uip_ethaddr.addr[0] << 16);
			break;
		case 36: //36.
			//yyy
			//u32Data = (eeprom_show.macaddr[5] << 24) + (eeprom_show.macaddr[4] << 16) + 
			//		(eeprom_show.macaddr[3] << 8) + (eeprom_show.macaddr[2]);
			u32Data = (uip_ethaddr.addr[5] << 24) + (uip_ethaddr.addr[4] << 16) + 
					(uip_ethaddr.addr[3] << 8) + (uip_ethaddr.addr[2]);
			atm_print("+ ------- Write Flash Mac ------- +\r\n");
			atm_print("+ ------- Due To ... Operate? ------- +\r\n");
			atm_print("+ %02x %02x %02x %02x %02x %02x\r\n",
				uip_ethaddr.addr[0], uip_ethaddr.addr[1], uip_ethaddr.addr[2],
				uip_ethaddr.addr[3], uip_ethaddr.addr[4], uip_ethaddr.addr[5]);
			/* In the same time, eeprom_show.macaddr is to be as uip_ethaddr.addr.
			 */
			memcpy(eeprom_show.macaddr, uip_ethaddr.addr, MAC_ADDR_LENGTH);
			break;
		case 37: //37.word11
			u32Data = eeprom_show.autoload;
			break;
		case 38: //38.word38 - VID/PID
			u32Data = eeprom_show.pid;
			u32Data = (u32Data << 16) + eeprom_show.vid;
			break;
		case 39: //39.word39 - 
			u32Data = eeprom_show.wakeupcontrol2;
			u32Data = (u32Data << 16) + eeprom_show.pincontrol;
			break;
		case 40: //40.word40 - 
			u32Data = eeprom_show.control3;
			break;
	}
	Write_AT_Data(u32Addr, u32Data);
}

static uint32_t Write_Active_Data(uint32_t start32Addr)
{
		uint32_t u32Addr = start32Addr;
		uint8_t offset;

		/* get data, already
		 */
		for(offset = 0; offset < TL_DATAFLASH_WORD_COUNT; offset++) {
			atm_set_line(offset, u32Addr); //dhcpc_mode, Role...
			u32Addr += 4;
		}
		return u32Addr;
}

/* Write active data, J
 */
void Write_AT_Show_DataFlash_MODEL_J(void)
{
	#if 1
#ifdef TL_FLASH_NOT_WRITE_DBG
		uint8_t n;
#endif
		uint32_t u32Addr;
		uint8_t i;

		hal_flash_erase_unit(StartAddress);

		if(hal_flash_erase_complete()){
		  //word(0) - Write TEST_PATTERN to Flash, Check Flash not empty
		  Write_AT_Data(StartAddress, TEST_PATTERN);
		  //word(1) ~ word(40)  - Write Active Data
		  u32Addr = Write_Active_Data(StartAddress + 4);
		}
		hal_flash_lock();

#ifdef TL_FLASH_NOT_WRITE_DBG
		atm_print(".wrFlash");
		n = ((u32Addr- StartAddress) >> 2);
		for(i = 0; i < n ; i ++){
			if (!(i%8))
				atm_print("\r\n");
			display_flash_data(StartAddress + (i << 2), u32DataFlash[i]); //udp_print(".HINT ..
		}
#endif
	#endif
}

/* Write active data, Y
 */
void Write_AT_Show_DataFlash_MODEL_Y(void)
{
	#ifdef TL_FLASH_NOT_WRITE_DBG
	uint8_t n, i;
	#endif
	uint32_t u32Addr = StartAddress;

	hal_flash_erase_unit(StartAddress);

	atm_print("flash_start_erase_sector[NEW] %x\r\n", StartAddress);
	atm_print("flash_erase_unit[NEW]: %s\r\n", hal_flash_erase_complete() ? "succeed" : "fail");
	  if(hal_flash_erase_complete()){
		  
			//word(0) ~ word(39)  - Write Active Data
		    u32Addr = Write_Active_Data(StartAddress + 0);
			
			//41.word41 - chksum
			u32Addr = Write_AT_Data(u32Addr, 0);
			
			//42.word42 - test pattern
			u32Addr = Write_AT_Data(u32Addr, TEST_PATTERN);
			
			//42.word15 - 
//			.u32Data = eeprom_show.ee_lastport;
//			u32Addr = _Write_AT_Data(u32Addr, u32Data);
		}
		hal_flash_lock();
		
#ifdef TL_FLASH_NOT_WRITE_DBG
		n = ((u32Addr- StartAddress) >> 2);
		atm_print(".wrFlash [NEW] : %d", n);
		for(i = 0; i < (n -2); i ++){
			if (!(i%8))
				atm_print("\r\n");
			display_flash_data(StartAddress + (i << 2), u32DataFlash[i]);
		}

		atm_print("\r\n");
		atm_print(".rdFlash [NEW][Check]\r\n");
		display_flash_data(StartAddress + (i << 2), u32DataFlash[i]);
		i++;
		display_flash_data(StartAddress + (i << 2), u32DataFlash[i]);
#endif

#ifdef TL_FLASH_NOT_WRITE_DBG
		/* J */
		udp_print(".wrFlash");
		n = ((u32Addr- StartAddress) >> 2);
		for(i = 0; i < n ; i ++){
			if (!(i%8))
				udp_print("\r\n");
			udp_print(".flash %x, %2u, %8x\r\n", StartAddress + (i << 2), i, u32DataFlash[i]);
		}
		/* Y */
#if 0
//		#define ETHERBRIDGE_TRANS_DBG
//		#ifdef ETHERBRIDGE_TRANS_DBG
//		#define eb_dbg(...)   udp_printf_log(__VA_ARGS__)
//		#else
//		#define eb_dbg(...)   do { } while (0)
//		#endif
		eb_dbg(".wrFlash");
		n = ((u32Addr- StartAddress) >> 2);
		for(i = 0; i < n ; i ++){
			if (!(i%8))
				eb_dbg("\r\n");
			eb_dbg(".flash %x, %2u, %8x\r\n", StartAddress + (i << 2), i, u32DataFlash[i]);
		}
#endif
#endif
}

#if 1 //i.e. #define DL_MODEL_MAKE DL_MODEL_J2 and/or #define DL_MODEL_MAKE DL_MODEL_Y2
extern uint32_t Read_AT_Data_Address2(uint32_t rdAddr, uint32_t *p32Addr);
//extern void Set_Read_AT_u32Addr2_data(uint32_t rdAddr2, uint32_t u32Data);
extern void Display_Page2_Param_J(uint8_t n);

void Testing_AT_Page2(void)
{
	uint32_t u32Addr; //No-used
	uint32_t u32Data;
	//[Testing ...]
	uint32_t next_data;
	uint32_t need_erase;

	atm_print("\r\n");
	u32Data = Read_AT_Data_Address2(StartAddress2, &u32Addr); //0
	Set_Read_AT_u32Addr2_data(StartAddress2, u32Data);
	Show_AT_Page2_count_data();
	Show_AT_Page2_license_data();

	if (is_license_avail(0)) {
	#if 1
		next_data = u32Data + 1;
		atm_print(". [%s] wtFlash %x [CTAddress2]: \t %X\r\n",
			PROJECT_MCU_NAME, StartAddress2, next_data);
		//if (tapdev =!= DM9051A_REV) {
		//	 ...
		//}
		need_erase = ((~u32Data) & next_data);
		if (tapdev == DM9051A_REV) {
			#if ALWAYS_RANDOM == 0
			hal_flash_update_word_pair(need_erase, StartAddress2, StartAddress2, next_data);
			#endif
		} else //Instead as if the implemented generate_random_number()/that dm9051_phc.c could.
			hal_flash_update_word_pair(need_erase, StartAddress2, StartAddress2, next_data);
	#endif
	#if 1
		u32Data = Read_AT_Data_Address2(StartAddress2, &u32Addr); //0
		Set_Read_AT_u32Addr2_data(StartAddress2, u32Data);
		#if 0
		/* omitted below: */
		Show_AT_Page2_count_data();
		#endif
	#endif
	}

	//.go
	eeprom_show.ee_lastport = u32Data;
}

void Testing_AT_Page20(void)
{
	uint32_t u32Addr; //No-used
	uint32_t u32Data;
	//[Testing ...]
	uint32_t next_data;
	uint32_t need_erase;

	if (is_license_avail(0)) {
	//	atm_print("\r\n");
		u32Data = Read_AT_Data_Address2(StartAddress2, &u32Addr); //0
		next_data = u32Data + 1;
		need_erase = ((~u32Data) & next_data);

		if (tapdev == DM9051A_REV) {
			#if ALWAYS_RANDOM == 0
			hal_flash_update_word_pair(need_erase, StartAddress2, StartAddress2, next_data);
			#endif
		} else //Instead as if the implemented generate_random_number()/that dm9051_phc.c could.
			hal_flash_update_word_pair(need_erase, StartAddress2, StartAddress2, next_data);

		//eeprom_show.ee_lastport = u32Data;

		u32Data = Read_AT_Data_Address2(StartAddress2, &u32Addr); //0
		Set_Read_AT_u32Addr2_data(StartAddress2, u32Data);
	}

	//.go
	eeprom_show.ee_lastport = u32Data;
}

/**
* @func:  xxx_Quiet
* @brief  純讀 DataFlash 到 at_show：不 printf、不回寫 flash。
*
*         供開機時在 UART 設定「之前」取得 UART 參數用。此時絕對不能 printf
*         （SER_PutChar() 會 while() 等 USART_FLAG_TC，UART 未設定會卡死），
*         也不能寫 flash（CLK_Configuration() 尚未執行）。
*
*         - 自行先檢查 magic（TEST_PATTERN，位置見 dataflash.h 的
*           DATAFLASH_MAGIC_OFFSET——寫在整份資料最後一個字，不是第一個
*           字），magic 不對就直接回傳 2，避免踩到 Read_AT_Show_DataFlash()
*           內 magic 分支唯一會執行到的 _printf("DataEmp")。
*         - magic 通過但 checksum 不符（少見：資料被局部改壞）的情況，
*           Read_AT_Show_DataFlash() 該分支本身不印任何東西，所以不需要
*           在這裡額外預檢查 checksum 也能維持「不 printf」的承諾。
*         - inc=0：不觸發 JOSRANDOM 的 ee_lastport erase/program 回寫。
*
* @retval 2 = flash 空白/無效（呼叫端應改用預設值），其餘同 Read_AT_Show_DataFlash()
*/
static void load_show_at_active_data(uint8_t show_active)
{
	/* get data
	 */
	load_at_active_data();
	unpack_buff_to_show(get_dataflash_model() ? 0 : 1); //= model_sel
#ifdef TL_FLASH_NOT_WRITE_DBG
	if (show_active) {
		//=Display_AT_Params();
			if (get_dataflash_model()) { //= model_sel
		atm_print("--- Display_AT_Params_J ---\r\n");
				Display_AT_Params_J(TL_PAT_AND_DATA_COUNT);
		atm_print("--- Display_Page2_Param_J ---\r\n");
				Display_Page2_Param_J(TL_PAGE2_WORD_COUNT);
			} else {
				Display_AT_Params_Y(TL_PAT_AND_DATA_COUNT);
			}
	}
#endif
	Testing_AT_Page2();
	at_type = at_show; /* copy to, counter-side to "Copy_AT_Type_to_Show" */
	eeprom_type = eeprom_show;
}
#endif

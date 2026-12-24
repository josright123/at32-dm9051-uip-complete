#ifndef __SSDK_DATAFLASH_DRV_H__
#define __SSDK_DATAFLASH_DRV_H__

/* Private define ------------------------------------------------------------*/
//#define StartAddress  ((uint32_t)0x08010000 - (1024 * 1))
//#define EndAddress 		((uint32_t)0x08010000)
#define TEST_PATTERN	(uint32_t)0x55AA55AA

#define TL_PATTERN_WORD_COUNT	1
#define TL_DATAFLASH_WORD_COUNT	40 //40 plus 1, plus 1
#define TL_BOOT_COUNTER_COUNT	1
#define TL_PAT_AND_DATA_COUNT	(TL_PATTERN_WORD_COUNT + TL_DATAFLASH_WORD_COUNT)
#define TL_TOTAL_COUNT			(TL_PATTERN_WORD_COUNT + TL_DATAFLASH_WORD_COUNT + TL_BOOT_COUNTER_COUNT)

#define TL_PAGE2_WORD_COUNT		2

#define DATAFLASH_DATA_WORDS    40u
#define DATAFLASH_MAGIC_OFFSET  ((DATAFLASH_DATA_WORDS + 1u) * 4u)

/* Dataflash APIs
 */

typedef enum {
	EVENT_BOOT_LOAD = 0,
	EVENT_LOGGING_LOAD,
	EVENT_SILENCE_LOAD,
} load_event_type_t;

typedef enum {
	LOAD_MODEL_LEGAVY = 0,
	LOAD_MODEL_NEW,
	LOAD_MODEL_CONST_DEFINE,
	LOAD_ON_MODEL_DEBUG,
	LOAD_ON_MODEL_QUIET,
} load_model_type_t;

#define DL_MODEL_J2			0
#define DL_MODEL_Y2			1
#define DL_MODEL_MAKE		DL_MODEL_Y2

uint8_t get_dataflash_model(void);

//uint8_t init_at_model(void);
uint8_t event_load_active_data(uint8_t ldtype);
void event_write_active_data(void); //void Write_AT_Show_DataFlash(void); //DISPATCHER

extern uint16_t load_at_active_data(void);

void set_new_offer_flag(void);
void clear_new_offer_flag(void);

#endif //__SSDK_DATAFLASH_DRV_H__

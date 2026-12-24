#ifndef __DATAFLASH_H__
#define __DATAFLASH_H__

//uint8_t detect_load_at_dataflash(void); //Detect_load_at_DataFlash()/Read_AT_DataFlash()

//uint8_t Read_AT_Show_DataFlash_Quiet(void); //instead to "Show_AT_DataFlash(void)"
//(_Read_AT_Show_DataFlash_Quiet/_Read_AT_Show_DataFlash)

uint8_t Read_AT_Show_DataFlash_MODEL_J(uint8_t inc);
uint8_t Read_AT_Show_DataFlash_MODEL_Y(uint8_t inc);
extern void Show_AT_Page2_count_data(void);
extern void Show_AT_Page2_license_data(void);

//uint32_t _Read_AT_Data(uint32_t *p32Addr);
//uint32_t _Write_AT_Data(uint32_t u32Addr, uint32_t u32Data);

//uint32_t Read_AT_Parms(void);

//uint8_t detect_at_succeed_debug(void);
//uint8_t detect_at_succeed(void);

//uint8_t detect_load_debug(void);
//uint8_t detect_load_quiet(void);

//extern uint8_t model_sel;

/* Dataflash APIs
 */
//X #define Read_to_buff_DataFlash load_at_active_data
//#define load_at_active_data Read_to_buff_DataFlash

//X uint16_t Read_to_buff_DataFlash(void);

//#define Show_Dump_the_buff_DataFlash show_at_active_data
//#define show_at_active_data Show_Dump_the_buff_DataFlash
//uint16_t Show_Dump_the_buff_DataFlash(void);

//#define Explore_the_buff_DataFlash explore_at_active_data
//#define explore_at_active_data Explore_the_buff_DataFlash
//uint16_t Explore_the_buff_DataFlash(void); //explorep/explore

void Copy_AT_Type_to_Show(void);

//#define Write_AT_Show_DataFlash write_and_show_active_data
////#define write_and_show_active_data Write_AT_Show_DataFlash
//void write_and_show_active_data(void); //void Write_AT_Show_DataFlash(void); //DISPATCHER //void Write_AT_DataFlash(void);

void event_show_active_data(void);
void event_expllore_active_data(void);

#endif //__DATAFLASH_H__

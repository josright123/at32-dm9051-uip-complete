#ifndef __HAL_SYSTEM_H__
#define __HAL_SYSTEM_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void hal_system_clock_config(void);
void hal_system_delay_init(void);
void hal_system_delay_ms(uint16_t nms);

//void hal_print(const char *format, ...);
#include "dm9051_port.h" //[TEMP]
#define hal_print hal_drv_print //[TEMP]

#ifdef __cplusplus
}
#endif

#endif /* __HAL_SYSTEM_H__ */

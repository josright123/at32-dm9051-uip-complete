#include <stdint.h>
#if 0
volatile uint32_t board_mstick = 0;

/* Called by
 * SysTick_Handler()
 */
void hhal_board_mstick_handler(uint32_t period_ms)
{
	board_mstick += period_ms;
}

uint32_t hhal_board_mstick(void)
{
	return board_mstick;
}
#endif

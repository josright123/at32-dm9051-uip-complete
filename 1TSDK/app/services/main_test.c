#include <stdio.h>
#include <stdint.h>

#include "dm9051.h"
#include "hal_system.h"

#include "net_control_config.h"

int main(void)
{
	uint16_t pid;

	hal_system_clock_config();
	//hal_mcu_delay_init();
//	usart_debug_udp_print_setup();
	//hal_mcu_delay_ms(30);
	usart_at_command_trans_setup();
	//hal_mcu_delay_ms(30);
//	project_delay_init();

	dm9051_conf();
	conf_log();
	pid = dm9051_probe();
	probe_log(pid);
	printf("EOT - End of Test\r\n");
	while (1);
}

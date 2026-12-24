#include "at32f403a_407_board.h" //#include <stdint.h>
//#include "developer_conf.h"
#include "dm9051.h"

void smode_init(uint32_t baudrate)
{
	CLK_Configuration(); //CLK_Configuration_f403a(); //CLK_Configuration_f413(); //CLK_Configuration_HSI_2030();
	uart_print_init(baudrate);
	udp_print("\r\n");
	udp_print("config.ok\r\n");
}
void smoke_test(void)
{
	udp_print("test.start\r\n");
	dm9051_conf();
	dm9051_init(NULL);
	udp_print("test.end\r\n");
	udp_print("smoke test done!\r\n");
}

int main(void)
{
	smode_init(115200);
	smoke_test();
	while (1) ;
}

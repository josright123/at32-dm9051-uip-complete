#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "dm9051_internal.h"
#include "dm9051.h"
#include "dm9051_phc.h"
//#include "main_control.h"
//#include "trans_level.h"
//#include "dm9051_diag_n.h"


int dm9051_dev_found = DMS_NETCARD_NOT_YET;
mac_t final_mac = {0, 0, 0, 0, 0, 0};

void dm9051_force_stop(void)
{
	if (!dm9051_dev_found)
		check_force_stop();
}

void dm9051_phc_start_clock(void)
{
	init_phc_random();
}

static int is_zero_ether_addr(const uint8_t *addr)
{
	return (*(const uint16_t *)(addr + 0) |
		*(const uint16_t *)(addr + 2) |
		*(const uint16_t *)(addr + 4)) == 0;
}

int validate_macaddr(const uint8_t *adr)
{
	return (!(0x01 & adr[0]) && !is_zero_ether_addr(adr));
}

int dm9051_set_mac(const uint8_t *mac)
{
	if (!validate_macaddr(mac))
		return 0;

	dm9051_cspi_set_par(mac);
	return 1;
}

int dm9051_get_mac(uint8_t *mac)
{
	dm9051_cspi_get_par(mac);
	return validate_macaddr(mac);
}

#define trace_print_eth_mac(s, adr)                          \
  DM9051_LOG("%s mac address %02x:%02x:%02x:%02x:%02x:%02x\r\n", \
         s, adr[0], adr[1], adr[2], adr[3], adr[4], adr[5])
#define trace_identified_eth_mac(head)                                                 \
  do                                                                              \
  {                                                                               \
    uint8_t addr[6];                                                              \
    memcpy(addr, identified_eth_mac(), MAC_ADDR_LENGTH); /*only for a trace log*/ \
    trace_print_eth_mac(head, addr);                                              \
  } while (0)

uint8_t *identified_eth_mac(void) // dr_mget_final_mac()
{
  return final_mac;
}
uint8_t *identify_eth_mac(const mac_t param) // dr_mset_final_mac()
{
//  if (param)
    memcpy(final_mac, param, MAC_ADDR_LENGTH);
//  else
//  {
//    /* random to chip */
//	uint32_t rand_val;
//	if (tapdev == DM9051A_REV) {
//		rand_val = phc_generate_random_number();
//	} else {
//		rand_val = //(rand() & 0xff) << 16 + (rand() & 0xff) << 8 + (rand() & 0xff);
//					phc_generate_random_number();
//	}

//    final_mac[0] = 0x00;
//    final_mac[1] = 0x60;
//    final_mac[2] = 0x6e;
//    final_mac[3] = (rand_val >> 16) & 0xff; //(uint8_t)rand() + 0; /*need real random*/
//    final_mac[4] = (rand_val >> 8) & 0xff; //(uint8_t)rand() + 1; /*need real random*/
//    final_mac[5] = rand_val & 0xff; //(uint8_t)rand() + 2; /*need real random*/
////DM9051_LOG("NON DM9051A_REV, identify_eth_mac.s1 (rand_val >> 16) & 0xff = %x\r\n", (rand_val >> 16) & 0xff);
////DM9051_LOG("NON DM9051A_REV, identify_eth_mac.s2 (rand_val >> 8) & 0xff = %x\r\n", (rand_val >> 8) & 0xff);
////DM9051_LOG("NON DM9051A_REV, identify_eth_mac.s3 (rand_val >> 0) & 0xff = %x\r\n", rand_val & 0xff);
////DM9051_LOG(" #-------------- identify_eth_mac(if to Pre-fetch); random mac %02x%02x%02x %02x%02x%02x ---\r\n",
////    final_mac[0], final_mac[1], final_mac[2], final_mac[3], final_mac[4], final_mac[5]);
//  }
  return final_mac;
}

/* run_data.core.dev_found, v.s.
 * dm9051_inf->force_stop_if_dm9051_not_found
 */
void check_force_stop(void)
{
  if (dm9051_inf->force_stop_if_dm9051_not_found)
  {
    while (1)
      ; /* System halt — DM9051 not found */
  }
}

void dm9051_cspi_phycore_on(uint16_t nms)
{
  hal_write_register(DM9051_GPR, 0x00); /* Power on PHY */
  hal_sw_delay_ms(nms);
}

static void ncr_compl_timeout(uint32_t timeout_ms)
{
	while (timeout_ms)
	{
		timeout_ms--;
		hal_sw_delay_ms(1);
		if (!(hal_read_register(DM9051_NCR) & DM9051_NCR_RESET))
			return;
		if (!timeout_ms)
			DM9051_LOG("ncr_compl_timeout(uint32_t timeout_ms) -- Check condition!\r\n");
	}
}

void dm9051_cspi_ncr_reset(uint16_t nms)
{
  hal_write_register(DM9051_NCR, DM9051_NCR_RESET);
  ncr_compl_timeout(nms);
}

void dm9051_cspi_core_reset(void)
{
  dm9051_cspi_phycore_on(25);
  dm9051_cspi_ncr_reset(5);
  dm9051_cspi_soft_default();
}

const uint8_t *dm9051_cspi_macaddr_process(const uint8_t *param_adr)
{
  //uint8_t *p = 
//  identify_eth_mac(NULL);
//  DM9051_LOG(" #-------------- random gen mac %02x%02x%02x %02X%02X%02X ---\r\n",
//	final_mac[0], final_mac[1], final_mac[2], final_mac[3], final_mac[4], final_mac[5]);
//  DM9051_LOG(" #-------------- random gen mac %02x%02x%02x %02X%02X%02X ---\r\n",
//	final_mac[0], final_mac[1], final_mac[2], final_mac[3], final_mac[4], final_mac[5]);

#if 1
  if (param_adr) {
    DM9051_LOG(" #-------------- init_setup(); eeprom mac %02x%02x%02x %02x%02x%02x ---\r\n",
      param_adr[0], param_adr[1], param_adr[2],
      param_adr[3], param_adr[4], param_adr[5]);
    DM9051_LOG(" #-------------- init_setup(); eeprom mac %02x%02x%02x %02x%02x%02x ---\r\n",
      param_adr[0], param_adr[1], param_adr[2],
      param_adr[3], param_adr[4], param_adr[5]);

    //if (validate_macaddr(param_adr))
    //{
    //  identify_eth_mac(param_adr);
    //  dm9051_cspi_set_par(identified_eth_mac());
    //  return;
    //}
	if (dm9051_set_mac(param_adr)) {
		identify_eth_mac(param_adr);
		return param_adr;
	}
  }
#endif

#if 1
  do {
	  uint8_t c_adr[6];
	  uint8_t valid = dm9051_get_mac(c_adr);
	  DM9051_LOG(" #-------------- init_setup(); efuse mac %02x%02x%02x %02x%02x%02x ---\r\n",
		c_adr[0], c_adr[1], c_adr[2],
		c_adr[3], c_adr[4], c_adr[5]);
	  DM9051_LOG(" #-------------- init_setup(); efuse mac %02x%02x%02x %02x%02x%02x ---\r\n",
		c_adr[0], c_adr[1], c_adr[2],
		c_adr[3], c_adr[4], c_adr[5]);
	  if (valid) {
		identify_eth_mac(c_adr);
		return identified_eth_mac();
	  }
	  trace_print_eth_mac("invalid.mac.s", c_adr);
  } while(0);
#endif
  
  return NULL;
//  //already is:
//  //final_mac[0] = 0x00;
//  //final_mac[1] = 0x60;
//  //final_mac[2] = 0x6e;
//  //final_mac[3] = (init_random_number >> 16) & 0xff;
//  //final_mac[4] = (init_random_number >> 8) & 0xff;
//  //final_mac[5] = init_random_number & 0xff;

//  DM9051_LOG(" #-------------- init_setup(); finally random mac %02x%02x%02x %02x%02x%02x ---\r\n",
//    final_mac[0], final_mac[1], final_mac[2],
//    final_mac[3], final_mac[4], final_mac[5]);
//  DM9051_LOG(" #-------------- init_setup(); finally random mac %02x%02x%02x %02x%02x%02x ---\r\n",
//    final_mac[0], final_mac[1], final_mac[2],
//    final_mac[3], final_mac[4], final_mac[5]);

//  trace_identified_eth_mac("random.mac.e");

//  //dm9051_cspi_set_par(identified_eth_mac());
//  //dm9051_set_mac(identified_eth_mac());
//  dm9051_set_mac(final_mac);
}

void dm9051_cspi_core_start1(void)
{
  dm9051_cspi_set_recv();
}

#if 0
//uint8_t init_check(void)
//{
//  /* verify device */
//  hal_transport_info(HAL_TRANSPORT_INFO_TYPE);
//  if (!env_chip_id_and_ticks())
//  {
//    check_force_stop();
//    DM9051_LOG("\r\n");
//    return 0; //NULL;
//  }
// //DM9051_LOG("env_chip_id.e\r\n");
//  return 1;
//}
#endif

void init_phc_random(void)
{
  dm9051_cspi_core_reset();
  phc_start_clock();
}

const uint8_t *init_setup(const uint8_t *adr)
{
  //run_data.core.dev_found = DMS_NETCARD_FOUND;
  dm9051_cspi_core_reset();
  phc_start_clock();
  if (!dm9051_cspi_macaddr_process(adr))
	return NULL;
  hal_interrupt_event_clear();
  hal_interrupt_enable();
  dm9051_cspi_core_start1();
  return identified_eth_mac();
}

const uint8_t *init_setup_mac(const uint8_t *adr)
{
  dm9051_cspi_macaddr_process(adr);
  hal_interrupt_event_clear();
  hal_interrupt_enable();
  dm9051_cspi_core_start1();
  return identified_eth_mac();
}

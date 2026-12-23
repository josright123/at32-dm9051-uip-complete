#include <stdarg.h>
#include <stdlib.h>
#include "dm9051_internal.h"
#include "dm9051.h"

//#define tapdev DM9051_REV
typedef enum {
	DM9051_REV = 0,
	DM9051A_REV = 1
} Rev_Type;

static const instance_data_t dm9051_def_inf = {
	DEFAULT_TX_CHECKSUM_ON,
	DEFAULT_RX_CHECKSUM_OFF,
	FORCE_MODE_10M_OFF,
	FORCE_FLOW_CONTROL_ON,
	FORCE_RCR_ALL_OFF,
	FORCE_STOP_IF_DM9051_NOT_FOUND_ON,
	DM9051_REV,
};

const struct instance_data *dm9051_inf = &dm9051_def_inf;

/* ver.c */
char *internal_get_dm9051_date(void)
{
	return dm9051_support_date;
}

char *internal_get_dm9051_release_num(void)
{
	return dm9051_release_num;
}

int dm9051_is_dm9051a(void)
{
	#if defined(DMPLUG_DM9051A)
	return 1;
	#else
  return dm9051_inf->tapdev == DM9051A_REV;
	#endif
}

const char *internal_active_interrupt_desc(void)
{
#if defined(DMPLUG_INT)
	#if defined(INT_CLKOUT)
	return "INT CLKOUT";
	#else
	return "INT";
	#endif
#else
	return "POL";
#endif
}

int internal_active_interrupt_mode(void)
{
#if defined(DMPLUG_INT)
	#if defined(INT_CLKOUT)
	return INPUT_MODE_INTERRUPT_CLKOUT;
	#else
	return INPUT_MODE_INTERRUPT;
	#endif
#else
	return INPUT_MODE_POLL;
#endif
}

void dm9051_spi_speed_conf(void)
{
	hal_transport_configure_speed();
}

uint32_t dm9051_spi_busclk(void)
{
	return hal_transport_busclk();
}

uint32_t dm9051_spi_divclk(void)
{
	return hal_transport_divclk();
}

void dm9051_spi_speed_print(void)
{
	hal_transport_print_speed();
}

void dm9051_cspi_soft_default(void)
{
  hal_write_register(DM9051_MBNDRY, BOUND_CONF_BIT);
  hal_write_register(DM9051_PPCR, PPCR_PAUSE_COUNT);
  hal_write_register(DM9051_LMCR, LMCR_MODE1);
  hal_write_register(DM9051_INTR, INTR_ACTIVE_LOW);
  if (dm9051_inf->tx_checksuming)
	hal_write_register(DM9051_CSCR, TCSCR_IPCS_ENABLE | TCSCR_UDPCS_ENABLE | TCSCR_TCPCS_ENABLE);
  if (dm9051_inf->rx_checksuming)
	hal_write_register(DM9051_RCSSR, RCSSR_RCSEN | RCSSR_DCSE);
  #if defined(INT_CLKOUT)
    hal_write_register(DM9051_IPCOCR, IPCOCR_CLKOUT | IPCOCR_DUTY_LEN);
  #endif
}

void dm9051_isr_enab(uint16_t *isr)
{
  *isr = hal_read_register(DM9051_ISR);
  hal_write_register(DM9051_ISR, (uint8_t)*isr);
}

void dm9051_imr_disab(void)
{
  hal_write_register(DM9051_IMR, IMR_PAR);
}

void dm9051_imr_enab(void)
{
  hal_write_register(DM9051_IMR, internal_active_interrupt_mode() == INPUT_MODE_POLL ? IMR_POL_DEFAULT : IMR_INT_DEFAULT);
}

void dm9051_cspi_disable_irq(void)
{
  dm9051_imr_disab();
}

void dm9051_cspi_enable_irq(uint16_t *isr)
{
  dm9051_isr_enab(isr);
  dm9051_imr_enab(); // dm9051_cspi_set_imr()
}

void dm9051_cspi_set_mar(void)
{
  int i;

  for (i = 0; i < 8; i++)
  {
    hal_write_register(DM9051_MAR + i, (i == 7) ? 0x80 : 0x00);
  }
}

void dm9051_cspi_set_rcr(int force_rcr_all)
{
  uint8_t val = RCR_DEFAULT | RCR_RXEN;

  hal_write_register(DM9051_RCR,
                force_rcr_all ? (val | RCR_ALL | RCR_PRMSC) : val);
}

void dm9051_cspi_set_fcr(void)
{
  if (dm9051_inf->force_flow_control)
  {
    hal_write_register(DM9051_FCR, FCR_DEFAULT);       //_FCR_DEFAULT1
    dm9051_cspi_phy_write(PHY_ADV_REG, 0x0400 | 0x01e1); // phy_write(04, flow)
  }
}

void dm9051_cspi_set_recv(void)
{
  /* Configure multicast addresses */
  dm9051_cspi_set_mar();

  dm9051_cspi_set_fcr();

  /* Configure interrupt settings */
  dm9051_imr_enab(); //~dm9051_cspi_set_imr(); directly

  /* Configure receive settings */
  SET_RCR();
}

int dm9051_interrupt_get(void)
{
#if defined(DMPLUG_INT)
  if (hal_interrupt_event_take()) {
    dm9051_cspi_disable_irq();
    return 1;
  }
  return 0;
#else
  return 1;
#endif
}

void dm9051_interrupt_reset(void)
{
#if defined(DMPLUG_INT)
	uint16_t isrs;
	dm9051_cspi_enable_irq(&isrs);
	hal_interrupt_service_complete();
#endif
}

void dm9051_interrupt_mask(void)
{
	dm9051_cspi_disable_irq();
}

void dm9051_interrupt_line_enable(void)
{
	hal_interrupt_enable();
}

static void ip_to_mac_multicast(uint32_t ip_addr, uint8_t *mac_addr)
{
	mac_addr[0] = 0x01;
	mac_addr[1] = 0x00;
	mac_addr[2] = 0x5E;
	mac_addr[3] = (uint8_t)((ip_addr >> 8) & 0x7F);
	mac_addr[4] = (uint8_t)((ip_addr >> 16) & 0xFF);
	mac_addr[5] = (uint8_t)((ip_addr >> 24) & 0xFF);
}

static uint32_t ether_crc(int length, const unsigned char *data)
{
	int i, j;
	uint32_t crc = 0xFFFFFFFF;

	for (j = 0; j < length; j++) {
		crc ^= data[j];
		for (i = 0; i < 8; i++) {
			if (crc & 1)
				crc = (crc >> 1) ^ 0xEDB88320;
			else
				crc >>= 1;
		}
	}
	return crc;
}

static uint8_t MacHash(const uint8_t *Mac)
{
	return ether_crc(6, Mac) & 0x3F;
}

static void Dm9051_Multicast_Modify_add(const unsigned char hash_value)
{
	unsigned char hash_group = hash_value / 8;
	unsigned char hash_bit = hash_value % 8;
	uint8_t mcast_hash[8];
	int i;

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	mcast_hash[hash_group] |= (1 << hash_bit);
	hal_write_register(DM9051_MAR + hash_group, mcast_hash[hash_group]);

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	DM9051_LOG("      OUT HASH: %02x %02x %02x %02x  %02x %02x %02x %02x\r\n",
		   mcast_hash[0], mcast_hash[1], mcast_hash[2], mcast_hash[3],
		   mcast_hash[4], mcast_hash[5], mcast_hash[6], mcast_hash[7]);
}

static void Dm9051_Multicast_Modify_del(const unsigned char hash_value)
{
	unsigned char hash_group = hash_value / 8;
	unsigned char hash_bit = hash_value % 8;
	uint8_t mcast_hash[8];
	int i;

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	mcast_hash[hash_group] &= ~(1 << hash_bit);
	hal_write_register(DM9051_MAR + hash_group, mcast_hash[hash_group]);

	for (i = 0; i < 8; i++)
		mcast_hash[i] = hal_read_register(DM9051_MAR + i);

	DM9051_LOG("      OUT HASH: %02x %02x %02x %02x  %02x %02x %02x %02x\r\n",
		   mcast_hash[0], mcast_hash[1], mcast_hash[2], mcast_hash[3],
		   mcast_hash[4], mcast_hash[5], mcast_hash[6], mcast_hash[7]);
}

static void dm9051_rx_mode_add_hash(const uint32_t ip_addr)
{
	uint8_t mac[6];
	uint8_t hash_val;

	ip_to_mac_multicast(ip_addr, mac);
	DM9051_LOG("[PTPD] ip_to_mac_multicast: ip %d.%d.%d.%d to mac %02x:%02x:%02x:%02x:%02x:%02x\r\n",
		   (ip_addr >> 0) & 0xff, (ip_addr >> 8) & 0xff,
		   (ip_addr >> 16) & 0xff, ip_addr >> 24,
		   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	hash_val = MacHash(mac);
	DM9051_LOG("     .MAC HASH: %02x:%02x:%02x:%02x:%02x:%02x= hash_val %u\r\n",
		   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], hash_val);
	Dm9051_Multicast_Modify_add(hash_val);
}

static void dm9051_rx_mode_del_hash(const uint32_t ip_addr)
{
	uint8_t mac[6];
	uint8_t hash_val;

	ip_to_mac_multicast(ip_addr, mac);
	hash_val = MacHash(mac);
	DM9051_LOG("     .MAC HASH: %02x:%02x:%02x:%02x:%02x:%02x= hash_val %u\r\n",
		   mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], hash_val);
	Dm9051_Multicast_Modify_del(hash_val);
}

void dm9051_igmp_ctrl(const uint32_t group, int op_action)
{
	switch (op_action) {
	case 1:
		dm9051_rx_mode_add_hash(group);
		break;
	case 0:
		dm9051_rx_mode_del_hash(group);
		break;
	}
}

void DM9051_LOG(const char *format, ...)
{
}

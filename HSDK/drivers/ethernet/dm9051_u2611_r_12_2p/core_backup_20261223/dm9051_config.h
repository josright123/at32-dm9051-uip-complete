#ifndef TSDK_DM9051_CONFIG_H
#define TSDK_DM9051_CONFIG_H

#define PLUG_DM9051A_REV
#ifdef PLUG_DM9051A_REV
#define DMPLUG_DM9051A
#endif

//#define PLUG_GPIO_RESET
#ifdef PLUG_GPIO_RESET
#define DMPLUG_GPIO_RESET
#endif

//#define PLUG_ENABLE_INT
//#define PLUG_INT_CLKOUT
#ifdef PLUG_ENABLE_INT
#define DMPLUG_INT
#ifdef PLUG_INT_CLKOUT
#define INT_CLKOUT
#endif
#endif

/* App Layer
 */
//#ifdef PLUG_SIMULATE_POLL
//#define DMPLUG_SIMULATE_POLL
//#endif

//#define PLUG_TOOLBOX
//#ifdef PLUG_TOOLBOX
//#define DMPLUG_TOOLBOX
//#ifdef PLUG_SHOW_RXPTR
//#define DMPLUG_BOOT_SHOW_RXPTR
//#endif
//#endif

//#ifdef PLUG_SHOW_RXDUMP
//#define DMPLUG_BOOT_SHOW_RXDUMP
//#endif

//#define PLUG_ETH_DEBUG_MODE
//#ifdef PLUG_ETH_DEBUG_MODE
//#define DM_ETH_DEBUG_MODE 1
//#else
//#define DM_ETH_DEBUG_MODE 0
//#endif

#define INPUT_MODE_POLL 0
#define INPUT_MODE_INTERRUPT 1
#define INPUT_MODE_INTERRUPT_CLKOUT 2

#define dm9051_support_date "dm9051_u2611"
#define dm9051_release_num "r_12_2p"
#define setup_not_found_str "DM9051 not found"
#define setup_found_str "DM9051 found"

#define DEFAULT_TX_CHECKSUM_OFF 0
#define DEFAULT_TX_CHECKSUM_ON 1
#define DEFAULT_RX_CHECKSUM_OFF 0
#define DEFAULT_RX_CHECKSUM_ON 1
#define FORCE_MODE_10M_OFF 0
#define FORCE_MODE_10M_ON 1
#define FORCE_FLOW_CONTROL_OFF 0
#define FORCE_FLOW_CONTROL_ON 1
#define FORCE_RCR_ALL_OFF 0
#define FORCE_RCR_ALL_ON 1
#define FORCE_STOP_IF_DM9051_NOT_FOUND_OFF 0
#define FORCE_STOP_IF_DM9051_NOT_FOUND_ON 1
#define DMS_NETCARD_NOT_YET 0
#define DMS_NETCARD_FOUND 1

typedef struct instance_data {
	int tx_checksuming;
	int rx_checksuming;
	int force_mode_10m;
	int force_flow_control;
	int force_rcr_all;
	int force_stop_if_dm9051_not_found;
	unsigned char tapdev;
} instance_data_t;

char *internal_get_dm9051_date(void);
char *internal_get_dm9051_release_num(void);
int dm9051_is_dm9051a(void);
const char *internal_active_interrupt_desc(void);
int internal_active_interrupt_mode(void);

/* Shared logging services currently provided by the Config implementation. */
void DM9051_LOG(const char *format, ...);

#endif

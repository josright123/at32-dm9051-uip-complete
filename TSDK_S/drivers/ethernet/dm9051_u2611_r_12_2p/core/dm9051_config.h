#ifndef TSDK_DM9051_CONFIG_H
#define TSDK_DM9051_CONFIG_H

/* ------------------------------------------------------------------ */
/* Board feature selection: change this block only.                    */
/* Value switches (1 = on, 0 = off); each may also be overridden      */
/* from the project preprocessor settings.  Every driver file         */
/* includes this header, so all of them see the same selection.       */
/* ------------------------------------------------------------------ */
#ifndef PLUG_DM9051A_REV
#define PLUG_DM9051A_REV 1   /* chip is DM9051A (PHC path on) */
#endif
#ifndef PLUG_GPIO_RESET
#define PLUG_GPIO_RESET  0   /* hardware reset via RST pin (PB8) */
#endif
#ifndef PLUG_ENABLE_INT
#define PLUG_ENABLE_INT  0   /* interrupt mode via INT pin (PC7); 0 = polling */
#endif
#ifndef PLUG_INT_CLKOUT
#define PLUG_INT_CLKOUT  0   /* CLKOUT pin output; requires PLUG_ENABLE_INT */
#endif

#if PLUG_INT_CLKOUT && !PLUG_ENABLE_INT
#error "PLUG_INT_CLKOUT requires PLUG_ENABLE_INT"
#endif

/* App-layer debug switches (reserved; same value-switch style). */
//#ifndef PLUG_SIMULATE_POLL
//#define PLUG_SIMULATE_POLL 0
//#endif
//#ifndef PLUG_TOOLBOX
//#define PLUG_TOOLBOX       0
//#endif
//#ifndef PLUG_SHOW_RXPTR
//#define PLUG_SHOW_RXPTR    0   /* requires PLUG_TOOLBOX */
//#endif
//#ifndef PLUG_SHOW_RXDUMP
//#define PLUG_SHOW_RXDUMP   0
//#endif
//#ifndef PLUG_ETH_DEBUG_MODE
//#define PLUG_ETH_DEBUG_MODE 0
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

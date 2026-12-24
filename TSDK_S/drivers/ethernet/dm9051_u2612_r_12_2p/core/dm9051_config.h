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
#ifndef PLUG_DM9051_LOG
#define PLUG_DM9051_LOG  0   /* driver log output via stdout */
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

/* Policy selection: value switches (1 = on, 0 = off), same style and
 * override rule as the PLUG_* switches above.  dm9051_config.c loads
 * them into dm9051_policy; dm9051.c reads the policy fields. */
#ifndef DM9051_CFG_TX_CHECKSUM
#define DM9051_CFG_TX_CHECKSUM          1   /* TX checksum offload */
#endif
#ifndef DM9051_CFG_RX_CHECKSUM
#define DM9051_CFG_RX_CHECKSUM          0   /* RX checksum offload */
#endif
#ifndef DM9051_CFG_FORCE_FLOW_CONTROL
#define DM9051_CFG_FORCE_FLOW_CONTROL   1   /* force flow control on */
#endif
#ifndef DM9051_CFG_FORCE_RCR_ALL
#define DM9051_CFG_FORCE_RCR_ALL        0   /* promiscuous receive */
#endif
#ifndef DM9051_CFG_FORCE_STOP_NOT_FOUND
#define DM9051_CFG_FORCE_STOP_NOT_FOUND 1   /* stop if chip not found */
#endif

#define INPUT_MODE_POLL 0
#define INPUT_MODE_INTERRUPT 1
#define INPUT_MODE_INTERRUPT_CLKOUT 2

#define DM9051_SUPPORT_DATE "dm9051_u2612"
#define DM9051_RELEASE_NUM "r_12_2p"


typedef struct dm9051_policy {
	int tx_checksuming;
	int rx_checksuming;
	int force_flow_control;
	int force_rcr_all;
	int force_stop_if_dm9051_not_found;
} dm9051_policy_t;

char *internal_get_dm9051_date(void);
char *internal_get_dm9051_release_num(void);
const char *internal_active_interrupt_desc(void);
int internal_active_interrupt_mode(void);

/* Shared logging services currently provided by the Config implementation. */
void DM9051_LOG(const char *format, ...);

#endif

/**
 * @file     dm9051_constants.h
 * @brief    DM9051 Ethernet Controller — register map, bit masks, HAL abstraction, types.
 */
#ifndef __DM9051_VER_H
#define __DM9051_VER_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* =========================================================================
 * Compiler Options Configuration begin
 * ========================================================================= */

/*
 * Interrupt Mode Configuration
 */
//#define PLUG_ENABLE_INT
#ifdef PLUG_ENABLE_INT
    #define DMPLUG_INT
    #ifdef PLUG_INT_CLKOUT
        #define INT_CLKOUT
    #endif
#endif

//0. Usage: Add "dm9051_toolbox.c" to project
#define PLUG_TOOLBOX
#ifdef PLUG_TOOLBOX
    #define DMPLUG_TOOLBOX
    //1
    //#define PLUG_SHOW_RXPTR
    #ifdef PLUG_SHOW_RXPTR
    #define DMPLUG_BOOT_SHOW_RXPTR
    #endif
#endif

//2
//#define PLUG_SHOW_RXDUMP
#ifdef PLUG_SHOW_RXDUMP
#define DMPLUG_BOOT_SHOW_RXDUMP
#endif

//3
#define PLUG_ETH_DEBUG_MODE
#ifdef PLUG_ETH_DEBUG_MODE
#define DM_ETH_DEBUG_MODE			1 // 1: Enable
#else
#define DM_ETH_DEBUG_MODE			0 // 0: Disable debug logging
#endif

//#define BOOT_SHOW_LOCALTIME		1

/* =========================================================================
 * Compiler Options Configuration end
 * ========================================================================= */

#define INPUT_MODE_POLL 0
#define INPUT_MODE_INTERRUPT 1
#define INPUT_MODE_INTERRUPT_CLKOUT 2

#define dm9051_support_date						"dm9051_u2603"
#define dm9051_release_num						"r_12_1p"
#define setup_not_found_str						"DM9051 not found"
#define setup_found_str							"DM9051 found"

#define DEFAULT_TX_CHECKSUM_OFF 0
#define DEFAULT_TX_CHECKSUM_ON 1
#define DEFAULT_RX_CHECKSUM_OFF 0
#define DEFAULT_RX_CHECKSUM_ON 1

#define FORCE_MODE_10M_OFF 0
#define FORCE_MODE_10M_ON 1 // 10M mode (Not implement in this version)

#define FORCE_FLOW_CONTROL_OFF 0
#define FORCE_FLOW_CONTROL_ON 1 // flow control mode

#define FORCE_RCR_ALL_OFF 0
#define FORCE_RCR_ALL_ON 1 // Pass all multi-cast

#define FORCE_STOP_IF_DM9051_NOT_FOUND_OFF 0
#define FORCE_STOP_IF_DM9051_NOT_FOUND_ON 1 // not pass through mode

#define DMS_NETCARD_NOT_YET 0
#define DMS_NETCARD_FOUND 1

#define MAC_ADDR_LENGTH         (6)
typedef uint8_t mac_t[MAC_ADDR_LENGTH];

/* =========================================================================
 * Register Address Map
 * ========================================================================= */
#define DM9051_NCR                (0x00)
#define DM9051_NSR                (0x01)
#define DM9051_TCR                (0x02)
#define DM9051_TSR1               (0x03)
#define DM9051_TSR2               (0x04)
#define DM9051_RCR                (0x05)
#define DM9051_RSR                (0x06)
#define DM9051_ROCR               (0x07)
#define DM9051_BPTR               (0x08)
#define DM9051_FCTR               (0x09)
#define DM9051_FCR                (0x0A)
#define DM9051_EPCR               (0x0B)
#define DM9051_EPAR               (0x0C)
#define DM9051_EPDRL              (0x0D)
#define DM9051_EPDRH              (0x0E)
#define DM9051_WCR                (0x0F)

#define DM9051_PAR                (0x10)
#define DM9051_MAR                (0x16)

#define DM9051_GPCR               (0x1e)
#define DM9051_GPR                (0x1f)
#define DM9051_TRPAL              (0x22)
#define DM9051_TRPAH              (0x23)
#define DM9051_RWPAL              (0x24)
#define DM9051_RWPAH              (0x25)

#define DM9051_VIDL               (0x28)
#define DM9051_VIDH               (0x29)
#define DM9051_PIDL               (0x2A)
#define DM9051_PIDH               (0x2B)

#define DM9051_CHIPR              (0x2C)
#define DM9051_TCR2               (0x2D)
#define DM9051_OTCR               (0x2E)
#define DM9051_SMCR               (0x2F)

#define DM9051_ATCR               (0x30)           /* early transmit control/status register */
#define DM9051_CSCR               (0x31)           /* check sum control register */
#define DM9051_RCSSR              (0x32)           /* receive check sum status register */

#define DM9051_PBCR               (0x38)
#define DM9051_INTR               (0x39)
#define DM9051_TXFSSR             (0x3B)
#define DM9051_PPCR               (0x3D)
#define DM9051_IPCOCR             (0x54)
#define DM9051_MPCR               (0x55)
#define DM9051_LMCR               (0x57)
#define DM9051_MBNDRY             (0x5E)

/* Remap Registers (SPI mode addresses) */
#define DM9051_MRCMDX             (0x70)
#define DM9051_MRRL               (0x74)
#define DM9051_MRRH               (0x75)
#define DM9051_TXPLL              (0x7C)
#define DM9051_TXPLH              (0x7D)
#define DM9051_ISR                (0x7E)
#define DM9051_IMR                (0x7F)

#define PHY_STATUS_REG            (0x01)           /* Basic Mode Status Register */

#define CHIPR_DM9051A            (0x19)
#define CHIPR_DM9051B            (0x1B)

#define DM9051_NCR_RESET         (0x01)
#define DM9051_IMR_OFF           (0x80)
#define DM9051_TCR2_SET          (0x90)           /* set one packet */
#define DM9051_RCR_SET           (0x31)
#define DM9051_BPTR_SET          (0x37)
#define DM9051_FCTR_SET          (0x38)
#define DM9051_FCR_SET           (0x28)

#define NCR_EXT_PHY              (1 << 7)
#define NCR_WAKEEN               (1 << 6)
#define NCR_FCOL                 (1 << 4)
#define NCR_FDX                  (1 << 3)
#define NCR_LBK                  (3 << 1)
#define NCR_RST                  (1 << 0)
#define NCR_DEFAULT              (0x0)             /* Disable Wakeup */

#define NSR_SPEED                (1 << 7)
#define NSR_LINKST               (1 << 6)
#define NSR_WAKEST               (1 << 5)
#define NSR_TX2END               (1 << 3)
#define NSR_TX1END               (1 << 2)
#define NSR_RXOV                 (1 << 1)
#define NSR_RXRDY                (1 << 0)
#define NSR_CLR_STATUS          (NSR_WAKEST | NSR_TX2END | NSR_TX1END)

#define TCR_RSV_BIT7           	 (1 << 7)		/* _15888_ */
#define TCR_TJDIS                (1 << 6)		/* _15888_ too */
#define TCR_EXCECM               (1 << 5)
#define TCR_PAD_DIS2             (1 << 4)
#define TCR_CRC_DIS2             (1 << 3)
#define TCR_PAD_DIS1             (1 << 2)
#define TCR_CRC_DIS1             (1 << 1)
#define TCR_TXREQ                (1 << 0)          /* Start TX */
#define TCR_DEFAULT              (0x0)

#define TSR_TJTO                 (1 << 7)
#define TSR_LC                   (1 << 6)
#define TSR_NC                   (1 << 5)
#define TSR_LCOL                 (1 << 4)
#define TSR_COL                  (1 << 3)
#define TSR_EC                   (1 << 2)

#define RCR_WTDIS                (1 << 6)
#define RCR_DIS_LONG             (1 << 5)
#define RCR_DIS_CRC              (1 << 4)
#define RCR_ALL                  (1 << 3)
#define RCR_RUNT                 (1 << 2)
#define RCR_PRMSC                (1 << 1)
#define RCR_RXEN                 (1 << 0)
#define RCR_DEFAULT              (RCR_DIS_LONG | RCR_DIS_CRC)

#define RSR_RF                   (1 << 7)
#define RSR_MF                   (1 << 6)
#define RSR_LCS                  (1 << 5)
#define RSR_RWTO                 (1 << 4)
#define RSR_PLE                  (1 << 3)
#define RSR_AE                   (1 << 2)
#define RSR_CE                   (1 << 1)
#define RSR_FOE                  (1 << 0)

#define INTR_ACTIVE_LOW          (1 << 0)

/* 0x0A */
#define FCR_TXPEN                (1 << 5)
#define FCR_BKPA                 (1 << 4)
#define FCR_BKPM                 (1 << 3)
#define FCR_FLCE                 (1 << 0)

/* 0x30 */
#define ATCR_TX_MODE2            (1 << 4)

/* CSCR (0x31) — TX Checksum Control */
#define TCSCR_UDPCS_ENABLE       (1 << 2)
#define TCSCR_TCPCS_ENABLE       (1 << 1)
#define TCSCR_IPCS_ENABLE        (1 << 0)

/* RCSSR (0x32) — RX Checksum Status */
#define RCSSR_UDPS               (1 << 7)
#define RCSSR_TCPS               (1 << 6)
#define RCSSR_IPS                (1 << 5)
#define RCSSR_UDPP               (1 << 4)
#define RCSSR_TCPP               (1 << 3)
#define RCSSR_IPP                (1 << 2)
#define RCSSR_RCSEN              (1 << 1)          // Receive Checksum Checking Enable
#define RCSSR_DCSE               (1 << 0)          // Discard Checksum Error Packet

/* rxb */
#define RXB_ERR                  (1 << 1)
#define RXB_RDY                  (1 << 0)

/* 0x3D */
/* Pause Packet Control Register - default = 1 */
#define PPCR_PAUSE_COUNT         0xF               // 0x08

/* 0x54 */
#define IPCOCR_CLKOUT            (1 << 7)
#define IPCOCR_DUTY_LEN          1

/* 0x57 */
/* LEDMode Control Register - LEDMode1 */
/* Value 0x81 : bit[7] = 1, bit[2] = 0, bit[1:0] = 01b */
#define LMCR_NEWMOD              (1 << 7)
#define LMCR_TYPED1              (1 << 1)
#define LMCR_TYPED0              (1 << 0)
#define LMCR_MODE1               (LMCR_NEWMOD | LMCR_TYPED0)

/* 0x5E */
#define MBNDRY_WORD              0
#define MBNDRY_BYTE              (1 << 7)

/* 0x7E */
#define ISR_PR                   (1 << 0)

/* 0x7F */
#define IMR_PAR                  (1 << 7)
#define IMR_PRM                  (1 << 0)
#define IMR_INT_DEFAULT          (IMR_PAR | IMR_PRM)
#define IMR_POL_DEFAULT          (IMR_PAR)

/* =========================================================================
 * Composite Defaults
 * ========================================================================= */
#define RSR_ERR_BITS             (RSR_RF | RSR_LCS | RSR_RWTO | \
                                RSR_AE | RSR_CE | RSR_FOE)
#define BPTR_DEFAULT             (0x3f)
#define FCTR_DEAFULT             (0x38)
#define FCR_DEFAULT              (FCR_TXPEN | FCR_BKPA | FCR_BKPM | FCR_FLCE)
#define SMCR_DEFAULT             (0x0)
#define PBCR_MAXDRIVE           (0x44)

/* =========================================================================
 * Types
 * ========================================================================= */

/* Boot-stage diagnostic state machine */
typedef enum {
    BOOT_STATE_INIT = 0,
    BOOT_STATE_RXB  = 1,
    BOOT_STATE_DUMP = 2,
    BOOT_STATE_END
} eth_boot_state_t;

/* Per-instance driver configuration */
typedef struct instance_data {
    int tx_checksuming;
    int rx_checksuming;
    int force_mode_10m;
    int force_flow_control;
    int force_rcr_all;
    int force_stop_if_dm9051_not_found;
} instance_data_t;

/* =========================================================================
 * Core Internal API
 * ========================================================================= */
const uint8_t *init_setup(const uint8_t *adr);
int env_chip_id_and_ticks(void);
void check_force_stop(void);
uint16_t cspi_get_chipid(void);
uint16_t cspi_get_status(void);

/* RX path */
uint8_t cspi_read_rxb(void);
void dm9051_read_rx_pointers(uint16_t *rwpa_wt, uint16_t *mdra_rd);
int rx_pointers_equ(uint16_t dummy_rwpa, uint16_t rd_now);
void rxb_zero_recover_print(char *head, char *tail, char *warnlinkdown, uint8_t rxbyte, uint16_t dummy_rwpa, uint16_t rd_now);
uint16_t print_zero_opt(char *warnlinkdown, uint16_t dummy_rwpa, uint16_t rd_now);
void validhead_pkt_print(uint8_t rxbyte);
#define NEQ_TIMES_RXPTR_HINT_TO_RST  3
int cspi_rx_ready(void);
//int toolbox_rx_ready(void);
uint16_t rx_head_takelen(uint8_t *receivedata);
uint16_t cspi_rx_head(void);
uint16_t cspi_rx_read(uint8_t *buff, uint16_t rx_len);

/* TX path */
uint16_t cspi_tx_packet_len(uint16_t len);
void cspi_tx_write(uint8_t *buf, uint16_t len);

/* Toolbox (toolbox_rx.c) */
uint16_t toolbox_rx(uint8_t *buf);
int dump_data(const uint8_t *packet_data, uint16_t packet_len);

//extern eth_boot_state_t ebs_state;
//extern int dump_cnt;

/* ============================================================
 * HAL abstraction table — three abstraction patterns:
 *
 *  [A] MCU Hardware I/O  (HAL_ -> hal_)
 *      Direct 1:1 map to MCU-specific SPI/GPIO operations.
 *      Replace hal_xxx implementation files when porting.
 *
 *  [B] MCU Service Wrap  (HAL_ -> hal_)
 *      Same HAL_->hal_ naming as [A]; wraps MCU timing library.
 *      Replace hal_delay_init / hal_delay_ms when porting.
 *
 *  [C] Davicom Timing    (HAL_davicom_ -> davicom_)
 *      Portable davicom driver algorithm layer.
 *      Only hal_davicom_clock_time() is MCU-specific.
 * ============================================================ */

/* --- [A] MCU Hardware I/O  (HAL_ -> hal_) ----------------------- */
//#define HAL_boards_initialize_bitbang  hal_bitbang_initialize
//#define HAL_boards_initialize_spi      HAL_boards_initialize_bitbang
#define HAL_boards_initialize_spi	hal_spi_initialize
#define HAL_boards_spi_info            hal_board_spi_info
#define HAL_spi_speed_info             hal_spi_speed_info
#define HAL_spi_info                   hal_spi_info
#define HAL_boards_initialize_int      hal_int_initialize
#define HAL_disable_mcu_irq            hal_disable_mcu_irq
#define HAL_enable_mcu_irq             hal_enable_mcu_irq
#define HAL_int_info                   hal_int_info
#define HAL_clr_int_event              hal_clr_int_event
#define HAL_get_int_event              hat_get_int_event
#define HAL_read_reg                   hal_read_reg
#define HAL_write_reg                  hal_write_reg
#define HAL_read_mem                   hal_read_mem
#define HAL_write_mem                  hal_write_mem

/** SPI info query indexes for hal_spi_info() */
typedef enum {
    SPI_INFO_INSTANCE = 0,   /* SPI peripheral instance name */
    SPI_INFO_PINS     = 1,   /* SPI pin assignment description */
    SPI_INFO_TYPE     = 2,   /* SPI type (bit-bang / hardware) */
    SPI_INFO_LABEL    = 3    /* Human-readable label */
} spi_info_idx_t;

const char *hhal_spi_info(int index);
void hal_spi_initialize(void);
void hal_stdpin_lo(void);
void hal_stdpin_hi(void);
uint8_t hal_transfer_spi_byte(uint8_t TxData);
//__inline uint8_t hal_transfer_spi_byte(uint8_t byte);
void hal_transfer_spi_buffer(uint8_t *rx, uint8_t *tx, uint16_t len);

void hal_board_spi_info(void);
void hal_spi_speed_info(void);
uint8_t   hal_read_reg(uint8_t reg);
void      hal_write_reg(uint8_t reg, uint8_t val);
void      hal_read_mem(uint8_t *buf, uint16_t len);
void      hal_write_mem(uint8_t *buf, uint16_t len);
const char *hal_spi_info(int idx);
void hal_active_interrupt_info(void);
uint32_t hal_int_initialize(void);
void hal_enable_mcu_irq(void);
void hal_disable_mcu_irq(void);
char *hal_int_info(int idx);
void hal_clr_int_event(uint32_t exint_line);
int hat_get_int_event(uint32_t exint_line);

/* --- [B] MCU Service Wrap  (HAL_ -> hal_) ----------------------- */
#define HAL_delay_init			hal_delay_init
#define HAL_delay_ms(ms)		hal_delay_ms(ms)

void hal_delay_init(void);
void hal_delay_ms(uint32_t ms);

/* --- [C] Davicom Timing  (HAL_davicom_ -> davicom_) ------------- */
/*     Clock source (MCU-specific) : hal_davicom_clock_time()       */
/*     Portable wait algorithms    : davicom_delay_us / _ms         */
#define DRIVER_INCREASE_MODE_CARDINALITY  10000    /* tune per MCU */
#define davicom_haltickcount              hal_davicom_clock_time
uint32_t hal_davicom_clock_time(void);  /* MCU-specific: replace when porting */

#define HAL_davicom_clock_count		davicom_haltickcount
#define HAL_davicom_delay_us		davicom_delay_us
#define HAL_davicom_delay_ms		davicom_delay_ms

void davicom_delay_us(uint32_t nus);
void davicom_delay_ms(uint16_t nms);

/* =========================================================================
 * Driver Constants
 * ========================================================================= */
#define DRVBUF_POOL_BUFSIZE        (1514 + 4)      /* Maximum Ethernet frame + header */
#define TX_CM_HEADLEN              4               /* TX continuous mode header */
#define TIMES_TO_RST               10

#define PHY_ADV_REG                (0x04)
#define DM9051_PHY                 (0x40)          /* PHY address 0x01 */
#define DM9051_PKT_RDY             (0x01)          /* Packet ready to receive */

#define DM9051_RX_BREAK(expression, handler)      \
        do {                                      \
                if ((expression)) {               \
                        handler;                  \
                }                                 \
        } while (0)

#define BOUND_CONF_BIT             MBNDRY_BYTE
#define BUS_SETUP1(f)
#define BUS_OPS1(f, bf, l)
#define SET_RCR()                  cspi_set_rcr(dm9051_inf->force_rcr_all)
#define SET_RCR_ALL()              cspi_set_rcr(FORCE_RCR_ALL_ON)
#define SET_TXPL(l)                cspi_tx_len(l)
#define PAD_LEN(len)               len

uint16_t cspi_phy_read(uint16_t uReg);
void cspi_get_par(uint8_t *adr);
void cspi_set_par(const uint8_t *adr);
void cspi_disble_irq(void);
void cspi_enable_irq(void);
void cspi_set_recv(void);
void tx_compl_timeout(uint8_t tcr_wr, uint32_t timeout_us);
uint16_t env_err_rsthdlr3(const char *format, ...);

/* Version info (implemented in dm9051_u2510.c) */
#define DRIVER_VERSION "dm9051_edriver %s"
char *dm_version_info(void);

#endif /* __DM9051_VER_H */

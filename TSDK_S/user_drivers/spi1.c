#include "at32f413.h"
#include "clock.h"
#include "clock-arch.h"

/* SPI 時鐘分頻：預設系統時鐘 HICK 8 MHz、APB2 不分頻，
DIV_2 → SPI 4 MHz，先求穩定；之後拉高系統時鐘時注意 SPI 先 ≤10 MHz */
#define BOARD_SPI_MCLK_DIV SPI_MCLK_DIV_2

/* ---- DM9051 接腳（Chang 提供） ---- */
#define BOARD_SPI SPI1
#define BOARD_SPI_CRM_CLOCK CRM_SPI1_PERIPH_CLOCK
#define BOARD_SCK_PORT GPIOA
#define BOARD_SCK_PIN GPIO_PINS_5
#define BOARD_MISO_PORT GPIOA
#define BOARD_MISO_PIN GPIO_PINS_6
#define BOARD_MOSI_PORT GPIOA
#define BOARD_MOSI_PIN GPIO_PINS_7
#define BOARD_CS_PORT GPIOA
#define BOARD_CS_PIN GPIO_PINS_4
#define BOARD_RST_PORT GPIOB
#define BOARD_RST_PIN GPIO_PINS_8
#define BOARD_INT_PORT          GPIOC
#define BOARD_INT_PIN           GPIO_PINS_7

extern volatile int systick_running;

void board_sw_delay_ms(uint32_t ms)
{
    if (systick_running) {
        clock_time_t start = clock_time();
        while ((clock_time_t)(clock_time() - start) < (clock_time_t)ms) {
        }
    } else {
        /* SysTick 未啟動時的忙等（以 HICK 8 MHz 粗估） */
        volatile uint32_t n;
        while (ms--) {
            for (n = 0; n < 2000; n++) {
            }
        }
    }
}

static void gpio_clock_enable(gpio_type *port)
{
    if (port == GPIOA) {
        crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    } else if (port == GPIOB) {
        crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);
    } else if (port == GPIOC) {
        crm_periph_clock_enable(CRM_GPIOC_PERIPH_CLOCK, TRUE);
    } else if (port == GPIOD) {
        crm_periph_clock_enable(CRM_GPIOD_PERIPH_CLOCK, TRUE);
    }
}

static void pin_output(gpio_type *port, uint16_t pin)
{
    gpio_init_type g;
    gpio_clock_enable(port);
    gpio_default_para_init(&g);
    g.gpio_mode = GPIO_MODE_OUTPUT;
    g.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    g.gpio_pull = GPIO_PULL_UP;
    g.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
    g.gpio_pins = pin;
    gpio_init(port, &g);
}

static void pin_mux(gpio_type *port, uint16_t pin, gpio_pull_type pull)
{
    gpio_init_type g;
    gpio_clock_enable(port);
    gpio_default_para_init(&g);
    g.gpio_mode = GPIO_MODE_MUX;
    g.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    g.gpio_pull = pull;
    g.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
    g.gpio_pins = pin;
    gpio_init(port, &g);
}

static void pin_input(gpio_type *port, uint16_t pin)
{
    gpio_init_type g;
    gpio_clock_enable(port);
    gpio_default_para_init(&g);
    g.gpio_mode = GPIO_MODE_INPUT;
    g.gpio_pull = GPIO_PULL_UP;
    g.gpio_pins = pin;
    gpio_init(port, &g);
}

void board_dm9051_rst(int high)
{
    if (high) {
        gpio_bits_set(BOARD_RST_PORT, BOARD_RST_PIN);
    } else {
        gpio_bits_reset(BOARD_RST_PORT, BOARD_RST_PIN);
    }
}

void board_dm9051_cs(int high)
{
    if (high) {
        gpio_bits_set(BOARD_CS_PORT, BOARD_CS_PIN);
    } else {
        gpio_bits_reset(BOARD_CS_PORT, BOARD_CS_PIN);
    }
}

uint8_t board_spi_transfer(uint8_t tx)
{
    while (spi_i2s_flag_get(BOARD_SPI, SPI_I2S_TDBE_FLAG) == RESET) {
    }
    spi_i2s_data_transmit(BOARD_SPI, tx);
    while (spi_i2s_flag_get(BOARD_SPI, SPI_I2S_RDBF_FLAG) == RESET) {
    }
    return (uint8_t)spi_i2s_data_receive(BOARD_SPI);
}

void board_spi_init(void)
{
    spi_init_type spi;

    /* PA15 預設為 JTAG JTDI：關 JTAG、保留 SWD，釋放 PA15 給 CS 用 */
    crm_periph_clock_enable(CRM_IOMUX_PERIPH_CLOCK, TRUE);
    gpio_pin_remap_config(SWJTAG_GMUX_010, TRUE);

    /* CS / RST 先拉高再設輸出，避免 DM9051 被誤觸發 */
    pin_output(BOARD_CS_PORT, BOARD_CS_PIN);
    pin_output(BOARD_RST_PORT, BOARD_RST_PIN);
    board_dm9051_cs(1);
    board_dm9051_rst(1);
    pin_input(BOARD_INT_PORT, BOARD_INT_PIN);   /* INT 預留，輪詢模式不用 */

    /* SPI1 預設腳位：SCK/MOSI 複用輸出、MISO 輸入（依官方 fullduplex_polling 範例） */
    pin_mux(BOARD_SCK_PORT, BOARD_SCK_PIN, GPIO_PULL_DOWN);
    pin_input(BOARD_MISO_PORT, BOARD_MISO_PIN);
    pin_mux(BOARD_MOSI_PORT, BOARD_MOSI_PIN, GPIO_PULL_UP);

    crm_periph_clock_enable(BOARD_SPI_CRM_CLOCK, TRUE);
    spi_default_para_init(&spi);
    spi.transmission_mode = SPI_TRANSMIT_FULL_DUPLEX;
    spi.master_slave_mode = SPI_MODE_MASTER;
    spi.mclk_freq_division = BOARD_SPI_MCLK_DIV;
    spi.first_bit_transmission = SPI_FIRST_BIT_MSB;
    spi.frame_bit_num = SPI_FRAME_8BIT;
    spi.clock_polarity = SPI_CLOCK_POLARITY_LOW;    /* mode 0 */
    spi.clock_phase = SPI_CLOCK_PHASE_1EDGE;        /* mode 0 */
    spi.cs_mode_selection = SPI_CS_SOFTWARE_MODE;
    spi_init(BOARD_SPI, &spi);
    spi_enable(BOARD_SPI, TRUE);
}

/*
 * board_config.c — AT32F413 板級函式範本
 *
 * 這支檔案補齊 board_config.h 宣告的 5 個函式，讓工程可以先完整
 * 編譯連結。函式本體目前是空範本：接腳確定後，依你的板子用
 * Artery BSP 的 SPI / GPIO 寫法填入 TODO 處即可，其餘檔案不用改。
 *
 * SPI 設定：主模式、8-bit、MSB first、mode 0 (CPOL=0, CPHA=0)、
 * 先用 <= 10 MHz 求穩定，通了再往上加。
 */
#include "board_config.h"

void board_spi_init(void)
{
    /* TODO: 開啟 GPIO 與 SPI 時鐘，設定 SCK/MISO/MOSI 為複用功能，
       CS、RST 為 GPIO 輸出（CS 預設拉高、RST 預設拉高），
       初始化 SPI 主模式後啟用。 */
}

uint8_t board_spi_transfer(uint8_t tx)
{
    /* TODO: 等待 TX buffer 空，寫入 tx；等待 RX 非空，回傳收到的 byte。
       範例流程（依 BSP 函式名調整）：
         while (spi_i2s_flag_get(SPIx, SPI_I2S_TDBE_FLAG) == RESET) {}
         spi_i2s_data_transmit(SPIx, tx);
         while (spi_i2s_flag_get(SPIx, SPI_I2S_RDBF_FLAG) == RESET) {}
         return (uint8_t)spi_i2s_data_receive(SPIx);
    */
    (void)tx;
    return 0;
}

void board_dm9051_cs(int high)
{
    /* TODO: CS GPIO 拉高/拉低 */
    (void)high;
}

void board_dm9051_rst(int high)
{
    /* TODO: RST GPIO 拉高/拉低（DM9051 為低電位 reset） */
    (void)high;
}

void board_delay_ms(uint32_t ms)
{
    /* TODO: 毫秒延遲（接 SysTick 計數或忙等皆可） */
    (void)ms;
}

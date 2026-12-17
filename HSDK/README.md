# AT32F413 + DM9051 + uIP Keil 工程（可直接開啟編譯）

解壓後用 Keil MDK 開啟 `projects\keil\f413\uip_dm9051.uvprojx` 即可，
所有路徑都是相對路徑，檔案都包在裡面，不用再抓 BSP 或 uIP。

## 相對你上傳的半成品修正了什麼
1. 補上缺的 `uip/psock.c`（hello-world 靠它，缺了會 link 不過）
2. 補上 BSP driver 原始碼：`at32f413_crm.c`、`at32f413_gpio.c`、
   `at32f413_spi.c`、`at32f413_misc.c`，及 `user/at32f413_conf.h`
3. Define 由 `AT32F413C8T7` 改為與 Device 一致的
   `AT32F413RCT7,USE_STDPERIPH_DRIVER`
   （RCT7 = 256 KB Flash / SRAM 預設 32 KB；若你的晶片不是 RCT7，
   在 Keil 的 Device 選項與 Define 一起改）
4. Linker 位址由 `0x1A000000 / 0x10000000` 改回
   `0x08000000`（Flash）/ `0x20000000`（SRAM）
5. 移除 AfterMake 的 ElfDwT 步驟（那是給 SPIM 的，與本專案無關）
6. 工程檔放在 `projects/keil/f413/`，路徑以 `..\..\..\` 回到根目錄

另外 `user/board_config.c` 已從空範本改為真實實作：
SPI1 主模式、8-bit、MSB first、mode 0、CS 軟體控制、SysTick 1 ms。
系統時鐘維持上電預設 HICK 8 MHz（SPI 約 4 MHz），不依賴外部晶振，先求通。

## 接腳（已依 Chang 提供填好）
SPI1 SCK=PA5、MISO=PA6、MOSI=PA7、CS=PA15、RST=PB8、INT=PC7。
INT 目前不用（輪詢），先設為輸入預留。
注意：PA15 預設是 JTAG 的 JTDI，程式會關閉 JTAG、保留 SWD 釋放 PA15，
燒錄/除錯請用 SWD。
IP 預設 192.168.1.100，依你的網段改。

## 驗證順序
1. Build 後下載，USART1（TX=PA9、115200 8N1）先印 `AT32F413_UIP_DM9051`，
   接著印 `DM9051 ID=90510A46`；也可 debugger Watch 看 `g_dm9051_id`
   → 不是就查接腳、CS、SPI mode，先不要查 uIP
2. 插網路線，Watch 看 `g_link_up` 是否變 1
3. 電腦 `ping 192.168.1.100`
4. `telnet 192.168.1.100 1000`，看到「Hello. What is your name?」，
   輸入名字後回「Hello <名字>」即完成

## 內容
- `projects/keil/f413/uip_dm9051.uvprojx` — Keil 工程（ARMCC V5、AT32F413RCT7、產生 hex；路徑以 `..\..\..\` 回到根目錄）
- `user/` — 主程式、DM9051 驅動、板級實作、uIP/BSP 設定
- `uip/`、`apps/`、`lib/` — uIP 1.0 核心與全部範例（工程只編 hello-world）
- `libraries/` — Artery AT32F413 Firmware Library V2.1.8 精簡版
  （CMSIS、startup、CRM/GPIO/SPI/MISC/USART driver；授權見 BSP-LICENSE.md）

注意：此工程已做路徑完整性與原始碼語法檢查，但尚未在你的板子上實測；
DM9051 驅動與 uIP 的上板行為以第 1 步 ID 讀取結果為準。

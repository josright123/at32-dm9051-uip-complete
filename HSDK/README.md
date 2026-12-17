# AT32F413 + DM9051 + uIP 完整包（Keil MDK）

上一版起始包只有 `user/` 膠水層，缺 uIP 核心與 hello-world 應用，
所以找不到 `hello_world_init()`。這一包補齊了，解壓後不用再去別處抓檔案。

## 內容
- `user/` — 板級與驅動層
  - `board_config.h` / `board_config.c` — 唯一要依接腳填的檔案（SPI 初始化、
    CS/RST GPIO、毫秒延遲；.c 已附空範本，工程可先完整編譯連結）
  - `dm9051.h` / `dm9051.c` — DM9051 輪詢式驅動（暫存器讀寫、初始化、收發封包）
  - `uip-conf.h` — uIP 設定（4 條連線、buffer 1500、掛 hello-world 應用）
  - `clock-arch.h` / `clock-arch.c` — uIP 計時，接 SysTick 毫秒計數
  - `main_uip_example.c` — 主迴圈範例（收封包 → uip_input → 送出；
    0.5 秒 periodic、10 秒 ARP；呼叫 `hello_world_init()` 監聽 port 1000）
- `uip/` — uIP 1.0 核心完整原始碼（uip.c、uip_arp.c、psock.c、timer.c、
  uiplib、uip-fw、uip-neighbor、uip-split 及全部標頭檔）
- `apps/` — uIP 官方範例應用全部附上
  - `apps/hello-world/` — 本專案用的最簡範例，`hello_world_init()` 在
    `hello-world.c`，宣告在 `hello-world.h`
  - 其餘 dhcpc、resolv、smtp、telnetd、webclient、webserver 為參考，
    不要同時編譯進同一個工程（每個應用都定義自己的 UIP_APPCALL，
    換應用時改 `user/uip-conf.h` 掛的標頭檔）
- `lib/` — memb 記憶體區塊配置（部分應用會用到）
- `doc-example-mainloop-with-arp.c` — 官方主迴圈範例（參考用）
- `uIP-README.txt`、`uip-1.0-changelog.txt` — 上游說明與版本紀錄
  （來源：https://github.com/adamdunkels/uip ，uIP 1.0 原始碼）

## 放進 Keil 工程
1. Include Paths 加上：`user`、`uip`、`apps/hello-world`、`lib`
2. 加入編譯的 .c 檔：
   - `user/board_config.c`、`user/dm9051.c`、`user/clock-arch.c`、
     `user/main_uip_example.c`（或把內容併入你現有的 main.c）
   - `uip/uip.c`、`uip/uip_arp.c`、`uip/psock.c`、`uip/timer.c`
   - `apps/hello-world/hello-world.c`
   （其餘 uip/*.c 與 apps/* 先不要加，需要時再加）
3. 填 `user/board_config.c` 的 TODO：SPI 主模式（8-bit、MSB first、
   mode 0、先 ≤10 MHz）、CS/RST GPIO、毫秒延遲。
   IP / MAC 在 `user/board_config.h` 改。
4. SysTick 每 1 ms 呼叫一次 `clock_tick_1ms()`。

## 驗證順序（不要跳步）
1. `dm9051_read_id()` 回傳 `0x90510A46` → SPI 通了。讀不到先查 CS、mode、接線。
2. `dm9051_link_up()` 為真 → 網路線和 PHY 通了。
3. 電腦 `ping 192.168.1.100`（或你填的 IP）有回應 → uIP + ARP 通了。
4. `telnet <IP> 1000` 看到「Hello. What is your name?」→ 完成。

## 注意
- IP 先用固定 IP，且要跟電腦同網段、不跟其他裝置衝突；MAC 先用範例值，
  同一網路不要有第二台用同一個。
- uIP 1.0 原始碼較舊，apps 範例未必經過完整測試；學習與原型適合，
  產品化需另外評估。
- DM9051 驅動暫存器設定參考 aozima/dm9051 開源驅動（Apache-2.0），
  已移除 RT-Thread 相依。

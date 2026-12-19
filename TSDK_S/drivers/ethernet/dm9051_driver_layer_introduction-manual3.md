# DM9051 驅動：三跳看懂硬體呼叫

## 主軸

```text
第 1 層                         第 2 層                    第 3 層
dm9051.c   ──────────────────> hal.c ───────────────────> hhal_xxx.c
網卡流程與復原                  組成硬體交易                操作 MCU 硬體
```

`dm9051.c` 與 `hal.c` 之間還有 `dm9051_init.c`、`dm9051_rx.c`、`dm9051_config.c`、`dm9051_bus.c` 等晶片功能模組。它們仍屬於第一層，負責 DM9051 專屬流程。

> **第一層決定做什麼，第二層組成硬體操作，第三層控制 MCU。**

## 三層總覽

靜態 SVG 向量圖，不依賴 Obsidian 的 Mermaid 渲染器；可點圖另開原尺寸。

![DM9051 驅動三層架構](./dm9051_driver_layers.svg)

| 層 | 主要檔案 | 工作 | 常見 API |
|---|---|---|---|
| 1 | `core/dm9051.c` 與晶片模組 | 網卡初始化、收發與復原 | `dm9051_init()`、`dm9051_rx()`、`dm9051_tx()` |
| 2 | `port/common/hal.c` | 組成 bus 與平台操作 | `hal_read_register()`、`hal_platform_reset()` |
| 3 | `port/ahb1/hhal_xxx.c` | 操作 MCU SPI、GPIO、IRQ | `hhal_spi_transfer_byte()`、`hhal_spi_cs_low()` |

## Header 所有權與依賴方向

| Header | 擁有者／使用者 | 界線 |
|---|---|---|
| `core/dm9051.h` | 網路 adapter、應用層 | 公開 `dm9051_*` 功能 API；不放 registers、core-private 或 MCU port 宣告。 |
| `core/dm9051_internal.h` | core 與 in-tree packet helpers | 晶片狀態、register/config 與內部 helper；不可當作 app 或 platform API。 |
| `core/dm9051_hal.h` | core、共用 HAL；部分 port source 使用共用設定／服務 | core 呼叫的通用 `hal_*` 介面。 |
| `port/dm9051_port.h` | 共用 HAL、被選用的 MCU port source | MCU-specific `hhal_*` 實作契約。 |

執行時呼叫由上往下：`dm9051_*` → `hal_*` → `hhal_*`；資料或狀態再沿呼叫鏈返回。上層 app 不應 include `dm9051_internal.h` 或 `dm9051_port.h`，core 也不應直接呼叫 `hhal_*`。`dm9051_hal.h` 目前仍包含 `hal_print()`、`hal_delay_ms()` 等共用服務，TSDK `main_control.c` 因此有直接使用 HAL header 的例外；尚未有跨 target 一致的 system logging contract，不宜以改 logger 或改 include path 假裝完成分層。

TSDK 的 `dm9051_read_rx_pointers()` 已只宣告於 `dm9051_internal.h`，由 RX／packet helper 使用，不屬於 `dm9051.h` 的 app API。

## 範例一：初始化如何走完三跳

```mermaid
sequenceDiagram
    participant APP as uIP / 應用
    participant D as dm9051.c
    participant I as 晶片功能模組
    participant H as hal.c
    participant P as hhal_xxx.c

    APP->>D: dm9051_conf()
    D->>H: hal_platform_initialize()
    H->>P: 初始化 transport / IRQ
    P-->>H: 平台資源就緒
    APP->>D: dm9051_init(mac)
    D->>H: hal_platform_reset()
    H->>P: RESET 腳位控制
    D->>I: 晶片識別與初始化
    I->>H: hal_read_register() / hal_write_register()
    H->>P: CS + SPI transaction
    P-->>I: register 資料／寫入完成
    I-->>APP: 回傳 MAC 或初始化結果
```

### 這段流程各自做什麼

1. **`dm9051.c`**：準備平台並編排初始化流程。
2. **晶片功能模組**：依 DM9051 規格識別晶片、設定 registers。
3. **`hal.c`**：處理 register 操作與 transaction 邊界。
4. **`hhal_xxx.c`**：控制目標 MCU 的 SPI 與腳位。

## 範例二：收包時資料如何往上回來

```mermaid
sequenceDiagram
    participant NET as uIP adapter
    participant D as dm9051.c
    participant R as dm9051_rx.c
    participant H as hal.c
    participant P as hhal_xxx.c

    NET->>D: dm9051_rx(buffer)
    D->>R: 檢查 RX 狀態與 header
    R->>H: hal_read_register(MRCMDX)
    H->>P: CS + SPI command
    P-->>R: RX 狀態
    R->>H: hal_read_data(header/frame)
    H->>P: burst read
    P-->>R: frame bytes
    R-->>D: frame 長度或錯誤狀態
    D-->>NET: frame 長度或 0
```

### RX 錯誤的責任歸屬

- `dm9051.c` 決定是否 reset 或恢復中斷。
- `dm9051_rx.c` 檢查 RX 狀態與長度，回報錯誤原因和值。
- `hal.c` 執行 bus／platform 操作，不決定復原政策。

目前不同 RX 錯誤仍走相同的 recovery 流程；後續可依錯誤原因採取不同處置。

## 註: 送包仍遵守三跳模式

```text
uIP → dm9051_tx() → 晶片 TX 流程
    → hal_write_register() / hal_write_data()
    → hhal_spi_* 傳輸
```

## 註: PHY access 也遵守三跳模式

晶片層依 DM9051 規格操作 `EPAR`、`EPCR`、`EPDR` 等 registers，再透過 `hal_bus_*` 和 MCU SPI port 完成交易。PHY 的 MDC/MDIO 訊號由 DM9051 控制器處理，MCU 端傳送的是 SPI transaction。


## 三層 APIs 解析

驅動程式 APIs 分散在 dm9051.c、dm9051_init.c、dm9051_rx.c 等代碼中。

### 第 1 層：DM9051 驅動 APIs

上層網路介面與應用透過 `dm9051_*` 使用網卡功能。

| API | 責任 |
|---|---|
| `dm9051_conf()`、`dm9051_init(mac)` | 準備平台並初始化晶片；回傳採用的 MAC。 |
| `dm9051_rx(buf)`、`dm9051_tx(buf, len)` | 接收或傳送 Ethernet frame。 |
| `dm9051_get_mac(mac)`、`dm9051_set_mac(mac)` | 讀取或設定 MAC 位址。 |
| `dm9051_interrupt_get()`、`dm9051_interrupt_reset()` | 取得中斷事件並完成中斷服務。 |
| `dm9051_rx_rdy_reg()`、`dm9051_status()` | 查詢 RX 就緒狀態與晶片狀態。 |
| `dm9051_tier1_reset()` | 提供驅動復原入口。 |
| `dm9051_info()` | 提供驅動資訊。 |
| `dm9051_spi_speed_conf()`、`dm9051_spi_speed_print()` | 設定或輸出 SPI 速度資訊。 |

### 實例：讀取 PID 與可供 ping 的兩個 `main()`

以下對照兩個測試專案：

| 測試專案 | 使用的 `main()` | 目的 |
|---|---|---|
| F413 `test_dm9051` (`SPI_UIP_F413`) | `app/services/main_test.c` | 初始化平台並讀取 PID；通過後輸出測試完成訊息，不初始化 MAC 或 uIP。 |
| F413 `test_dm9051_addping` (`SPI_UIP_F413`) | `app/services/main_test_addping1.c` | 讀取 PID、初始化 MAC；設定靜態 IP 後輪詢收發 Ethernet 封包，讓 uIP 處理 IP/ARP。 |

Keil 專案的來源選擇也不同：`f413_uip/test_dm9051.uvprojx` 將
`main_test.c` 設為 `IncludeInBuild=1`；`f413_uip/test_dm9051_addping.uvprojx`
則停用 `main_test.c`，並納入 `main_test_addping1.c`。兩者 target 都是
`SPI_UIP_F413`；ping 專案另外定義 `TEST_DM9051_PING`。

#### 流程對照

| 階段 | PID 測試 | uIP / ping 測試 | 是否為 `dm9051_*` API |
|---|---|---|---|
| MCU 與 UART 準備 | 設定系統時鐘、delay、debug UART、AT UART | 相同 | 否；是 board/HAL 初始化 |
| 平台與傳輸初始化 | <strong><big><code>dm9051_conf()</code></big></strong> | <strong><big><code>dm9051_conf()</code></big></strong> | 是 |
| 晶片識別 | <strong><big><code>dm9051_probe()</code></big></strong>，將回傳值交給 `probe_log(pid)` | 相同 | 是 |
| MAC 初始化 | 不呼叫 | <strong><big><code>dm9051_init(NULL)</code></big></strong>；若無 MAC，以 <strong><big><code>dm9051_setup_random(randmac)</code></big></strong> 備援 | 僅 ping 測試 |
| 網路堆疊 | 無 | 設定 IP、netmask、gateway，初始化 uIP/ARP | 否；是 uIP API |
| 收發 | 不呼叫 | <strong><big><code>dm9051_rx()</code></big></strong> 收包，uIP/ARP 處理後以 <strong><big><code>dm9051_tx()</code></big></strong> 回送 | 是 |
| 結束方式 | 印出測試完成訊息後等待 | 持續輪詢 | — |

#### PID 測試的 `main()`

程式碼以 C 語法色彩呈現；DM9051 驅動 API 以粗體藍色標出。

<pre style="background:#000;color:#fff;font-family:Consolas,'Courier New',monospace;font-size:15px;line-height:1.55;padding:16px;overflow-x:auto;border:1px solid #444;border-radius:6px;"><code><span style="color:#ff7b72;">int</span> <span style="color:#d2a8ff;font-weight:700;">main</span>(<span style="color:#ff7b72;">void</span>)
{
	<span style="color:#f2cc60;">uint16_t</span> pid;

	<span style="color:#79c0ff;">hal_system_clock_config</span>();
	<span style="color:#79c0ff;">hal_mcu_delay_init</span>();
	<span style="color:#79c0ff;">usart_debug_udp_print_setup</span>();
	<span style="color:#79c0ff;">hal_mcu_delay_ms</span>(<span style="color:#ffa657;">30</span>);
	<span style="color:#79c0ff;">usart_at_command_trans_setup</span>();
	<span style="color:#79c0ff;">hal_mcu_delay_ms</span>(<span style="color:#ffa657;">30</span>);

	<strong style="color:#5ee7ff;font-weight:800;">dm9051_conf()</strong>;
	<span style="color:#79c0ff;">conf_log</span>();
	pid = <strong style="color:#5ee7ff;font-weight:800;">dm9051_probe()</strong>;
	<span style="color:#79c0ff;">probe_log</span>(pid);
	<span style="color:#79c0ff;">printf</span>(<span style="color:#7ee787;">"EOT - End of Test\r\n"</span>);
	<span style="color:#ff7b72;">while</span> (<span style="color:#ffa657;">1</span>);
}</code></pre>

PID 專案直接呼叫的 DM9051 API 只有
<strong><code>dm9051_conf()</code></strong> 與
<strong><code>dm9051_probe()</code></strong>。`conf_log()` 與 `probe_log()`
是記錄輔助函式；`dm9051_probe()` 回傳晶片識別值，`probe_log()` 在 PID
不是 `0x9051` 時停住。通過檢查後輸出完成訊息，不進入 MAC 初始化或收包流程。

#### uIP / ping 測試的 `main()`

<pre style="background:#000;color:#fff;font-family:Consolas,'Courier New',monospace;font-size:15px;line-height:1.55;padding:16px;overflow-x:auto;border:1px solid #444;border-radius:6px;"><code><span style="color:#ff7b72;">int</span> <span style="color:#d2a8ff;font-weight:700;">main</span>(<span style="color:#ff7b72;">void</span>)
{
	<span style="color:#f2cc60;">uint16_t</span> pid;
	<span style="color:#ff7b72;">const</span> <span style="color:#f2cc60;">uint8_t</span> *mac;
	<span style="color:#f2cc60;">uip_ipaddr_t</span> ip, mask, gateway;

	<span style="color:#79c0ff;">hal_system_clock_config</span>();
	<span style="color:#79c0ff;">hal_mcu_delay_init</span>();
	<span style="color:#79c0ff;">usart_debug_udp_print_setup</span>();
	<span style="color:#79c0ff;">hal_mcu_delay_ms</span>(<span style="color:#ffa657;">30</span>);
	<span style="color:#79c0ff;">usart_at_command_trans_setup</span>();
	<span style="color:#79c0ff;">hal_mcu_delay_ms</span>(<span style="color:#ffa657;">30</span>);

	<strong style="color:#5ee7ff;font-weight:800;">dm9051_conf()</strong>;
	<span style="color:#79c0ff;">conf_log</span>();
	pid = <strong style="color:#5ee7ff;font-weight:800;">dm9051_probe()</strong>;
	<span style="color:#79c0ff;">probe_log</span>(pid);

	mac = <strong style="color:#5ee7ff;font-weight:800;">dm9051_init(NULL)</strong>;
	<span style="color:#ff7b72;">if</span> (!mac) {
		<span style="color:#f2cc60;">uint8_t</span> randmac[<span style="color:#ffa657;">6</span>];
		<span style="color:#79c0ff;">random_addr</span>(randmac);
		mac = <strong style="color:#5ee7ff;font-weight:800;">dm9051_setup_random(randmac)</strong>;
	}
	<span style="color:#79c0ff;">mac_log</span>(mac);

	<span style="color:#79c0ff;">uip_ipaddr</span>(&amp;ip, <span style="color:#ffa657;">192</span>, <span style="color:#ffa657;">168</span>, <span style="color:#ffa657;">6</span>, <span style="color:#ffa657;">100</span>);
	<span style="color:#79c0ff;">uip_ipaddr</span>(&amp;mask, <span style="color:#ffa657;">255</span>, <span style="color:#ffa657;">255</span>, <span style="color:#ffa657;">255</span>, <span style="color:#ffa657;">0</span>);
	<span style="color:#79c0ff;">uip_ipaddr</span>(&amp;gateway, <span style="color:#ffa657;">192</span>, <span style="color:#ffa657;">168</span>, <span style="color:#ffa657;">6</span>, <span style="color:#ffa657;">254</span>);

	<span style="color:#79c0ff;">uip_init</span>();
	<span style="color:#79c0ff;">uip_arp_init</span>();
	<span style="color:#79c0ff;">memcpy</span>(uip_ethaddr.addr, mac, <span style="color:#79c0ff;">sizeof</span>(uip_ethaddr.addr));
	<span style="color:#79c0ff;">uip_sethostaddr</span>(ip);
	<span style="color:#79c0ff;">uip_setnetmask</span>(mask);
	<span style="color:#79c0ff;">uip_setdraddr</span>(gateway);
	<span style="color:#79c0ff;">ip_log</span>(ip);

	<span style="color:#ff7b72;">while</span> (<span style="color:#ffa657;">1</span>) {
		uip_len = <strong style="color:#5ee7ff;font-weight:800;">dm9051_rx(uip_buf)</strong>;
		<span style="color:#ff7b72;">if</span> (uip_len == <span style="color:#ffa657;">0</span>) {
			<span style="color:#ff7b72;">continue</span>;
		}

		<span style="color:#ff7b72;">if</span> (BUF-&gt;type == <span style="color:#79c0ff;">htons</span>(<span style="color:#d2a8ff;">UIP_ETHTYPE_IP</span>)) {
			<span style="color:#79c0ff;">uip_arp_ipin</span>();
			<span style="color:#79c0ff;">uip_input</span>();
			<span style="color:#ff7b72;">if</span> (uip_len &gt; <span style="color:#ffa657;">0</span>) {
				<span style="color:#79c0ff;">uip_arp_out</span>();
				<strong style="color:#5ee7ff;font-weight:800;">dm9051_tx(uip_buf, uip_len)</strong>;
			}
		} <span style="color:#ff7b72;">else if</span> (BUF-&gt;type == <span style="color:#79c0ff;">htons</span>(<span style="color:#d2a8ff;">UIP_ETHTYPE_ARP</span>)) {
			<span style="color:#79c0ff;">uip_arp_arpin</span>();
			<span style="color:#ff7b72;">if</span> (uip_len &gt; <span style="color:#ffa657;">0</span>) {
				<strong style="color:#5ee7ff;font-weight:800;">dm9051_tx(uip_buf, uip_len)</strong>;
			}
		}
	}
}</code></pre>

相較於 PID 測試，ping 專案額外呼叫 **`dm9051_init()`**，必要時以
**`dm9051_setup_random()`** 設定備援 MAC，並透過 **`dm9051_rx()`** /
**`dm9051_tx()`** 收送封包。IP 封包交給 `uip_input()` 處理，ARP 封包交給
`uip_arp_arpin()` 處理；必要時 uIP 產生的回覆再由 **`dm9051_tx()`** 送出。
因此 ping 回應是「DM9051 收發封包 + uIP 處理 IP/ICMP」共同完成，並沒有
**`dm9051_ping()`** 這類驅動 API。測試端需使用同網段設定，例如
`192.168.6.100/24`，才能依此範例連線測試。
`uip_ipaddr_t` 是 uIP 的位址陣列，程式用 `uip_ipaddr()` 寫入各個 octet，
而不是用 `=` 指派陣列。

#### 實際執行 Log 與 Ping 驗證畫面

PID 測試專案的 UART 輸出：

```text
+$
+$ [DRIVER AT32F413] SPI CLK: PCLK2_Frequency 100 MHz / 4 = SPI 25.000 MHz
+$

DM9051 found: 9051
EOT - End of Test
```

PID 測試只呼叫 `dm9051_conf()` 與 `dm9051_probe()`，不呼叫 MAC 初始化，
因此不會輸出 `[DM9051] MAC`。

uIP / ping 測試專案的 UART 輸出範例：

```text
+$
+$ [DRIVER AT32F413] SPI CLK: PCLK2_Frequency 100 MHz / 4 = SPI 25.000 MHz
+$

DM9051 found: 9051
[DM9051] MAC 00:60:6E:E2:7D:FB
[PING] IP 192.168.6.100
```

MAC 內容依晶片讀取到的位址而定；若晶片未提供可用 MAC，程式才呼叫
`random_addr()` 產生備援位址（目前固定為 `00:60:6E:25:26:27`），再交給
`dm9051_setup_random()` 設定。

從電腦執行 `PING 192.168.6.100 -t` 的畫面如下；連續收到回覆，顯示
DM9051 封包收發與 uIP ping 回覆流程正常。

![Windows 命令提示字元持續收到 192.168.6.100 的 ping 回覆](./dm9051_ping_success_192.168.6.100.png)

#### 從公開 API 導讀到 `dm9051.c` 與晶片模組

| `main()` 呼叫 | `dm9051.c` 的工作 | 下一步可追的驅動實作 |
|---|---|---|
| `dm9051_conf()` | 查詢 transport 資訊並初始化平台／中斷環境 | `hal_platform_initialize()` 等 HAL API |
| `dm9051_probe()` | reset 晶片並讀取 chip ID | `dm9051_cspi_get_chipid()` → `dm9051_bus.c` 的 PID register read → `hal_read_register()` |
| `dm9051_init(NULL)` | ping 專案進入 `init_setup()`，reset 核心、讀取／採用晶片 MAC 並啟動晶片 | `dm9051_init.c` 的 `dm9051_cspi_macaddr_process()`；PID 專案不呼叫 |
| `dm9051_setup_random(randmac)` | 晶片 MAC 初始化失敗時，以應用提供的備援 MAC 執行 `init_setup_mac()` | ping 專案先呼叫 `random_addr()` 產生備援位址，再由 `dm9051_init.c` 設定 MAC 並啟動接收 |
| `dm9051_rx(uip_buf)` | 檢查 RX 狀態、讀取封包，遇錯誤則執行 recovery | `dm9051_rx.c` 的 `dm9051_cspi_rx_ready()`、`dm9051_cspi_rx_head()`、`dm9051_cspi_rx_read()` |
| `dm9051_tx(uip_buf, uip_len)` | 檢查／設定 TX 長度、寫入封包並等待傳送完成 | `dm9051_rx.c` 的 `dm9051_cspi_tx_packet_len()`、`dm9051_cspi_tx_write()` |

以上「下一步」是驅動內部呼叫，應用 `main()` 不直接呼叫這些
`dm9051_cspi_*` helper。晶片模組再透過 `hal_*` 將 register 或資料操作交給
HAL，最後由 MCU port 執行 SPI 與腳位控制；這也對應本手冊的三層分工。

F413/uIP 這次刻意排除 driver 的 linker 測試，列出 15 個未解析符號。依 caller 分類如下：

| 呼叫端 | 呼叫的 driver API |
|---|---|
| `trans_strings.o` | `dm9051_get_mac()` |
| `net_port_uip_runtime.o` | `dm9051_interrupt_get()`、`dm9051_interrupt_reset()`、`dm9051_rx()`、`dm9051_rx_rdy_reg()`、`dm9051_tier1_reset()`、`dm9051_tx()` |
| `at_base_cmd.o` | `dm9051_set_mac()` |
| `link.o` | `dm9051_status()` |
| `eth_packet_core.o` | `dm9051_conf()`、`dm9051_info()`、`dm9051_init()`、`dm9051_spi_speed_conf()`、`dm9051_spi_speed_print()` |
| `dm9051_rx.o` | `dm9051_read_rx_pointers()`，屬於晶片驅動內部 helper，不是應用層呼叫；封包輔助模組也會使用 |

因此，這份 linker 清單涵蓋了該 F413/uIP 組態中觀察到的上層 driver 呼叫；15 個符號中有 14 個屬於網路／應用整合介面，1 個是驅動內部依賴。它不等於整個 SDK 所有 target 的 API 清單。

其他公開宣告也有不同使用範圍：`dm9051_igmp_ctrl()`、`dm9051_read_regs_info()` 只由未選取的 legacy `lwip_port.c` copies 引用；TSDK/SSDK/SDK 共 22 個 Keil projects 均未編入這些 copies。`ethernetif_v51.c` 是另一份未選取的 alternate adapter。F413 LWIP test projects 使用 `app/services/main_test_addping1_lw1_dhcpc_web.c` 的 app-owned netif glue，直接呼叫公開 DM9051 API，不依賴這些 adapters。`dm9051_phy_write()` 只在啟用 `DMPLUG_SOFT_MDIX` 時由 `net_state_machine.c` 呼叫，目前該選項未啟用。

### 第 2 層：通用 HAL APIs

`hal.c` 把晶片操作整理為 bus、platform、interrupt 與 transport 介面。hal.c 轉接 reset、transport 與 interrupt 服務；它是共用 HAL 的實作樞紐。

| API 群 | 代表 API | 責任 |
|---|---|---|
| Register | `hal_read_register()`、`hal_write_register()` | 讀寫 DM9051 register。 |
| Frame data | `hal_read_data()`、`hal_write_data()` | 讀寫 RX/TX buffer。 |
| Platform | `hal_platform_initialize()`、`hal_platform_reset()` | 初始化平台資源並執行 reset。 |
| Interrupt | `hal_interrupt_enable()`、`hal_interrupt_event_take()`、`hal_interrupt_event_clear()`、`hal_interrupt_service_complete()` | 啟用、取得、清除中斷事件並完成服務。 |
| Transport | `hal_transport_configure_speed()`、`hal_transport_info()`、`hal_transport_print_speed()` | 設定速度或取得 transport 資訊。 |

HAL層透過這些 API 操作硬體，不需知道 MCU 的 SPI peripheral 或 GPIO 腳位。

### 第 3 層：MCU-specific APIs

移植需要切換的目標MCU週邊控制代碼，名稱明確帶有 hhal_，避免和通用 hal_* 混淆。

| API 群 | 代表 API | MCU 工作 |
|---|---|---|
| SPI CS | `hhal_spi_cs_low()`、`hhal_spi_cs_high()` | 控制 DM9051 的 CS 腳位。 |
| SPI 傳輸 | `hhal_spi_transfer_byte()`、`hhal_spi_transfer_buffer()` | 傳送或接收 SPI 資料。 |
| Transport | `hhal_transport_initialize()`、`hhal_transport_configure_speed()`、`hhal_transport_info()`、`hhal_transport_print_speed()` | 初始化、設定及回報 MCU transport。 |
| RESET / IRQ | `hhal_rst_initialize()`、`hhal_rst_lo()`、`hhal_rst_hi()`、`hhal_interrupt_initialize()`、`hhal_interrupt_enable()`、`hhal_interrupt_event_clear()`、`hhal_interrupt_event_take()`、`hhal_interrupt_service_complete()` | 控制 reset 腳位與 MCU 中斷資源；IRQ handler 名稱由各 MCU 平台決定。 |

對 SPI、transport 設定／資訊的實作，因此出現 hhal_spi_* 與 hhal_transport_* 前綴。 這三個介面邊界都是真正的連結依賴。
正常組態需要每一層都提供對應實作。

### hhal_xxx.c 檔案群

```text
SPI實作
`hhal_f403a_spi1.c`
`hhal_f413_spi1.c`
`hhal_mh2203_spi1.c`
`hhal_mh2203_spi1_dma.c`
`hhal_mh2203_bitbang.c`
```

```text
GPIO實作
`hhal_mcu_rst_none.c`
`hhal_f413_rst8.c`
`hhal_mh2203_rst7.c`
```

```text
INT實作 (選配)
`hhal_f403a_int7.c`
`hhal_f413_int7.c`
`hhal_mh2203_int6.c
```


## 結尾：三層的分工界線

```text
dm9051.c   ：決定網卡流程與晶片操作
hal.c      ：提供通用硬體操作介面
hhal_xxx.c ：執行 MCU 的 SPI、CS、RESET、IRQ 動作
```

調整網卡流程看第一層，調整硬體 transaction 看第二層，移植 MCU 周邊看第三層。
若要更換 MCU 或 SPI 號，主要替換第 3 層；若要調整初始化、RX recovery 的政策，則由第 1 層編排。這就是分層帶來的可維護性。

## 備註

- 本節的完整性結論限於 F413/uIP 目前 source list 與提供的刻意排除 linker 測試；其他 target、LWIP 組態或啟用條件不同時，需重新盤點。刻意排除 source 的結果不是正常組態建置或硬體驗證的證明。

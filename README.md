# ESP32-C5 双固件项目：SDR 频谱仪 + C-RID 远程识别（ST7789 320×240 + 5 键）

## 实物图

手搓实机拍摄的照片（模拟渲染图见下面「界面预览」）：

<table width="100%">
<thead>
<tr>
<th width="29.6%" align="center">手持成品（正面）</th>
<th width="32.1%" align="center">手持背面</th>
<th width="38.3%" align="center">裸板</th>
</tr>
</thead>
<tbody>
<tr>
<td width="29.6%" align="center"><img src="docs/photos/device-handheld.png" width="100%" alt="手持成品，屏幕显示 5.8 GHz 频谱"></td>
<td width="32.1%" align="center"><img src="docs/photos/device-handheld-back.png" width="100%" alt="手持成品背面，3D 打印外壳、天线与充放电模块"></td>
<td width="38.3%" align="center"><img src="docs/photos/device-board.png" width="100%" alt="裸板正面，ESP32-C5 + ST7789 屏 + 5 个按键"><br><img src="docs/photos/device-board-back.png" width="100%" alt="裸板背面，5×7 洞洞板、杜邦线走线与 21700 电池"></td>
</tr>
<tr>
<td>3D打印外壳 + 双频天线，屏幕跑 SDR 频谱（ch120 / 5600 MHz）</td>
<td>背面：内部充放电一体模块、21700 电池仓与 SMA 天线座，esp32模块支持直接GPIO接口拔插更换</td>
<td>ESP32-C5 + 3.2" ST7789 + 5 个按键，背后是主控板，转3.3V模块负责给主控板和屏幕供电，转5V充放电一体模块可给其他设备充电，配5000毫安21700电池；下图为背面：5×7 洞洞板、杜邦线走线、21700 电池与升压/充放电模块</td>
</tr>
</tbody>
</table>

**硬件**：DZQJ ESP32-C5 开发板（16 MB Flash，板载 WS2812）· 三创优视 3.2" ST7789 240×320 SPI 屏（横屏使用）· 5 个按键 · 蜂鸣器

## 物料清单

整机是手搓的，两块核心件都来自淘宝现货，价格是购买时的实付价，仅供参照：

| 器件 | 型号 / 说明 | 价格 | 图片 |
|---|---|---|---|
| 主控板 | ESP32-C5 开发板（DZQJ旗舰店），16 MB Flash，双 USB-C，板载 WS2812 状态灯，BOOT 键即 GPIO28，连接设备使用右边的高速USB口 | ¥35 | <img src="docs/photos/esp32-c5-board.png" width="260" alt="DZQJ ESP32-C5 开发板"> |
| 显示屏 | 三创优视 3.2" TFT，240×320，ST7789 驱动，SPI 接口，彩色 8 针显示模组 | ¥30 | <img src="docs/photos/tft-3.2-st7789.png" width="300" alt="三创优视 3.2 寸 ST7789 SPI 8 针 TFT 模组"> |

其余件：5 个轻触按键、无源蜂鸣器、3D 打印外壳、2.4/5.8 GHz 双频天线、SMA 座、21700 电池与 5V 充放电一体模块，见上方「实物图」。

## 无屏幕也能切换固件（v0.0.4 新增）

只拿一块 ESP32-C5 核心板、不接屏幕时，不用改代码，也不用连电脑：**开机 5 秒内**按板上的 **BOOT** 键即可选择要启动的固件，靠板载 RGB 灯看结果。

| 操作 | 灯光反馈 | 结果 |
|---|---|---|
| 第 1 次按 BOOT | 红灯闪 2 次 | 选中 **SDR 频谱仪** |
| 再按一次 | 蓝灯闪 2 次 | 选中 **C-RID 远程识别** |
| 继续按 | 红 / 蓝交替 | 在两个固件之间切换 |
| 最后一次按键后等 5 秒 | 灯灭 | 自动启动当前选中的固件 |

- **BOOT 键**：GPIO28（低有效，内部上拉）；**RGB 灯**：GPIO27 的 WS2812，由 RMT 驱动
- **带屏设备不受影响**：不按 BOOT 就一直停在原来的双固件菜单，5 个按键逻辑完全不变
- **回菜单**：断电重开即可（两个固件启动时都会把 otadata 清回 launcher）
- 注意：BOOT 要在**通电之后**按；在复位瞬间按住会被 ROM 当成下载模式

把两个项目合成**一个可烧录的 16 MB 镜像**，开机用同一块 ST7789 屏和 5 个按键选择进入哪套固件：

- `←` 进入 **SDR 频谱仪**（esp-sdr `tft` 分支的 C5 固件）
- `→` 进入 **C-RID**（China Remote ID 扫描/模拟固件，新增本地 TFT 显示）

两套功能各自是**独立编译的 app 镜像**，运行时互不加载、互不干扰；只在每次开机时做一次选择。

## 配套客户端

显示屏不是唯一能看数据的地方。两套固件都保留了各自的上位机通道，本地 TFT 只是多一路显示。

**SDR 频谱仪**：本固件完整保留 esp-sdr 的串口协议（`INFO` / `FREQ` / `GAIN` / `CAP16`…），所以下面两个客户端都能直接连：

| 客户端 | 平台 | 连接方式 |
|---|---|---|
| [ESP32_C5_Wifi_spectrum_analyzer](https://github.com/sd1471123/ESP32_C5_Wifi_spectrum_analyzer) | Windows / Linux（Python + Qt） | USB 线接板子的 **USB（native）** 口，选 COM 口连接；走 UART/CH343 口也行，速度约一半 |
| [ESP32_C5_Wifi_SDR_android](https://github.com/sd1471123/ESP32_C5_Wifi_SDR_android) | Android（USB OTG） | 用**数据线**接同一个 USB 口（OTG 转接头或 OTG 线）；手机供电不足时用带电源的 OTG 分线或 Y 线 |

名字里的 "Wi-Fi" 指的是**它分析 Wi-Fi 频段**，数据并不走无线：电脑插 USB 线、手机插 USB OTG 数据线，**两边都必须有线**——这块板子的 Wi-Fi 射频整个让给了频谱采样，没有富余链路去传数据。

本地 TFT 与客户端可以同时用：板子继续自己画频谱，客户端发 `CAP16` 抓数据时会短暂接管射频，抓完再还给 UI。

> **别用客户端的 `flash_c5.py` 刷这块板子**：那会写入官方 esp-sdr 单固件，把双启动菜单和 C-RID 一起覆盖掉。客户端只需要连已经刷好的串口，不用刷机。

**C-RID**：板子开 softAP，两种方式都行：

| 方式 | 说明 |
|---|---|
| 浏览器 | 手机/电脑连 C-RID 的热点（名字以 `ESP32-CRID-` 开头），打开 <https://192.168.4.1>（**是 https**，80 端口只做跳转）。**默认 WiFi 密码请到我的项目说明里查看**：[esp32-ChinaRemoteID_Scan_Sim](https://github.com/sd1471123/esp32-ChinaRemoteID_Scan_Sim) |
| Android | 以 [esp32-ChinaRemoteID_Scan_Sim](https://github.com/sd1471123/esp32-ChinaRemoteID_Scan_Sim) 仓库的 `android/` 为准（APK 也在它的 Releases）。本仓库 `rid/android/` 是历史快照，不再单独维护。BLE 优先，没连蓝牙时回落到热点 HTTPS；**OTA 升级必须连热点**，BLE 传不动 1.3 MB 的固件 |

雷达页需要手机告诉板子自身位置：网页在“接收监测”卡片点 **使用手机定位**，或 Android 客户端连接后自动上报（约 4 秒一次，走 `GET /api/selfpos`，蓝牙和热点都行）。坐标只存设备 RAM，不写 NVS，也不影响发射配置；手机断开后沿用最后一次定位继续显示。

## 界面预览

![九个页面总览](docs/screens/overview.png)

上面是**模拟渲染**图，不是相机拍屏：像素由固件自己的字库（`font5x7` / `font7x12`）和页面里写死的坐标逐个画出来，所以字号、行距、每行能塞多少字、灰阶配色都与实物一致，只是没有 IPS 视角、背光溢出这类光学效果。这样也方便改了 UI 之后重新出图对照。

总览按使用顺序排列：开机菜单 → SDR 两个频段 → C-RID 状态 / 目标 / 雷达 / 详情 / 配置 / 关于。

| 页面 | 截图 |
|---|---|
| 开机菜单（`←`/`B` 进 SDR，`→`/`M` 进 C-RID） | [`01-boot-menu.png`](docs/screens/01-boot-menu.png) |
| SDR 2.4 GHz：三个宽峰 + 13 格等分信道条 | [`02-sdr-2g4.png`](docs/screens/02-sdr-2g4.png) |
| SDR 5.8 GHz：窄峰群 + 29 格频率轴，带 RADAR / SAT / ISM 区段 | [`03-sdr-5g8.png`](docs/screens/03-sdr-5g8.png) |
| C-RID 状态页（参数总览） | [`04-rid-status.png`](docs/screens/04-rid-status.png) |
| C-RID 接收目标列表 | [`05-rid-targets.png`](docs/screens/05-rid-targets.png) |
| C-RID 雷达页（同心圈 + 方位打点 + 自动量程） | [`10-rid-radar.png`](docs/screens/10-rid-radar.png) |
| 目标详情（12 行字段，只刷数值） | [`06-rid-detail.png`](docs/screens/06-rid-detail.png) |
| 配置列表（编辑项从同页进入） | [`07-rid-config.png`](docs/screens/07-rid-config.png) |
| 关于页（版本 / 分区 / 背光档位） | [`09-rid-about.png`](docs/screens/09-rid-about.png) |

2.4G 和 5.8G 两张图能看出信道条的两种画法：2.4 GHz 信道间隔只有 5 MHz 但每个占 20 MHz，按频率画会互相压成一团，所以固件改成 13 个等分格；5.8 GHz 信道本来就不重叠，就直接摆到频率轴上，RADAR / SAT / ISM 三段空隙自然露出来。

重新出图（每张同时输出 1× 和 2× 两版）：

```bash
python tools/make_screenshots.py --scale 2
```

## 目录

```
C5mix/
├── launcher/          开机选择菜单（factory 分区）
├── sdr/               esp-sdr tft 分支（ota_0 分区，已打合并补丁）
├── rid/               C-RID（ota_1/ota_2 分区，已加 TFT 显示）
├── common/
│   ├── panel/         共用的 ST7789 + 5 按键 + 蜂鸣器驱动（原样取自 sdr tft 分支）
│   └── dualboot/      启动目标切换 / OTA 状态确认
├── partitions/        合并后的 16MB 分区表（各工程各有一份拷贝）
├── tools/             构建 / 烧录脚本、模拟截图、发布打包（package_release.py）
└── docs/              架构说明；docs/screens/ 是模拟截图，docs/photos/ 是实机照片
```

源码基线：
- `sdr/` ← `sd1471123/esp-sdr` 的 `tft` 分支，commit `c7288b0db6e4255ca98d7a76fb12c388ad356733`
- `rid/` ← `sd1471123/esp32-ChinaRemoteID_Scan_Sim`，commit `5c50d795af86dbcd2cedfc222d8b928bde49055e`

## 硬件接线（与 esp-sdr tft 分支完全一致）

| 屏幕 8 针 | ESP32-C5 |
|---|---|
| GND | GND |
| VCC | 3V3 |
| SCL | GPIO6 |
| SDI | GPIO7 |
| RESET | GPIO5 |
| AO / DC | GPIO4 |
| CS | GPIO10 |
| BL | GPIO23（**不要直连**，用 S8050 低边开关或接 3V3 常亮） |

| 功能 | GPIO |
|---|---|
| ← | GPIO0 |
| → | GPIO1 |
| B（频段） | GPIO8 |
| M（模式） | GPIO9 |
| R（旋转） | GPIO24 |
| 蜂鸣器 | GPIO25 |

### PCF8563 RTC 时钟模块（可选）

C-RID 固件支持外接 **PCF8563T / PCF8563** RTC（I2C，7 位地址 `0x51`，100 kHz）。
不接也能正常用；接上后由纽扣电池（CR2032 等）在断电期间继续走时，**上电即带真实时间**，
GB42590 / GB46750 的时间戳和轨迹日志从第一帧起就是真实时间，不用等手机连上网页授时。
网页打开后仍会用手机时间校准一次并写回 RTC（之后每 10 分钟再校准 / 写回），抵消晶振漂移。

| PCF8563 模块 | ESP32-C5 | ESP32-S3（57×28 板） |
|---|---|---|
| VCC | 3V3 | 3V3 |
| GND | GND | GND |
| SDA | GPIO3 | GPIO15 |
| SCL | GPIO26 | GPIO16 |
| INT | 不接 | 不接 |
| COT / CLKOUT | 不接 | 不接 |

- **供电用 3.3 V**，不要接 5 V：模块自带上拉时会把 SDA/SCL 拉到 5 V，超出 ESP32 引脚耐压。
  SDA/SCL 各需 4.7 kΩ～10 kΩ 上拉到 3V3，常见模块已焊好；固件同时打开了芯片内部弱上拉兜底。
- 引脚宏分别在 `common/panel/board_c5_lcd.h`（`RTC_I2C_SDA_PIN` / `RTC_I2C_SCL_PIN`）和
  `common/panel/board_s3.h`，要换脚只改这两处。这两个引脚也已计入 `UI_RESERVED_PINS`。
- 引脚避让表（为什么是这几个脚）：

| GPIO | ESP32-C5 | ESP32-S3 |
|---|---|---|
| 0 | 按键 ← | BOOT 键 / 按键 ←，兼 strapping |
| 1 | 按键 → | 按键 →（预留） |
| 2 | strapping，避开 | 空闲（可用，但夹在 1 和 3 之间） |
| 3 | **RTC SDA** | strapping，避开 |
| 4 | LCD AO/DC | LCD AO/DC |
| 5 | LCD RESET | LCD RESET |
| 6 | LCD SCL | LCD SCL |
| 7 | LCD SDI(MOSI)，兼 strapping | LCD SDI(MOSI) |
| 8 | 按键 B（频段） | 按键 B（频段） |
| 9 | 按键 M（模式） | 按键 M（模式） |
| 10 | LCD CS | LCD CS |
| 11 | UART0 TX（板载 USB 转串口） | 空闲（S3 可用，为与 C5 统一规则避开） |
| 12 | UART0 RX（板载 USB 转串口） | 空闲（同上） |
| 13 | USB D-（原生 USB） | 空闲（S3 可用，同上避开） |
| 14 | USB D+（原生 USB） | 空闲（同上） |
| 15 | SPICS1（带 PSRAM 模组）/ 官方排针 NC | **RTC SDA** |
| 16 | SPI Flash/PSRAM | **RTC SCL** |
| 17 | SPI Flash/PSRAM | 空闲 |
| 18 | SPI Flash/PSRAM | 空闲 |
| 19 | SPI Flash/PSRAM | USB D- |
| 20 | SPI Flash/PSRAM | USB D+ |
| 21 | SPI Flash/PSRAM | 空闲 |
| 22 | SPI Flash/PSRAM | 无此脚 |
| 23 | LCD 背光 BL | LCD 背光 BL |
| 24 | 按键 R（旋转） | 按键 R（旋转，预留） |
| 25 | 蜂鸣器 | 蜂鸣器 |
| 26 | **RTC SCL** | SPI Flash/PSRAM |
| 27 | 板载 RGB（WS2812），兼 strapping | SPI Flash/PSRAM |
| 28 | BOOT 键，兼 strapping | SPI Flash/PSRAM |
| 29–32 | 无此脚 | SPI Flash/PSRAM |
| 33–37 | 无此脚 | 八线 PSRAM（N16R8 占用） |
| 38 | 无此脚 | 空闲 |
| 39–42 | 无此脚 | 空闲（39–42 兼 JTAG，调试走 USB 时可用） |
| 43–44 | 无此脚 | UART0 TX/RX（板载 TX/RX 排针） |
| 45–46 | 无此脚 | strapping，避开 |
| 47 | 无此脚 | 空闲 |
| 48 | 无此脚 | 板载 RGB（WS2812） |

结论：**C5 的 SDA = GPIO3、SCL = GPIO26**（GPIO3 是 C5 上最靠前的真正空闲脚，4/5 已被屏幕占用、2 是 strapping、11/12 是串口桥、13/14 是 USB、15 不可用、16–22 是 Flash/PSRAM）；**S3 的 SDA = GPIO15、SCL = GPIO16**（排针上相邻、无复用冲突；比它靠前的 2 孤立、3 是 strapping、11–14 虽可用但与 C5 的 UART0/USB 引脚撞号，为避免两块板接错线统一避开）。ESP32 的 I2C 走 GPIO 交换矩阵，任意空闲 GPIO 都能做 SDA/SCL，选脚纯粹是避让冲突。
- 首次使用：装好纽扣电池（不装电池也能用，只是断电丢时间）→ 上电 → 连热点打开网页，让手机授时一次写进 RTC。
  之后断电再上电会自动从 RTC 恢复。
- 电池没电 / 被拔掉时芯片的 **VL** 标志会置位，固件判定 RTC 时间无效并回退到「等网页授时」，不会拿错时间去发报文；
  屏幕「关于」页 `RTC` 一行显示 `none`（未接）/ `PCF8563 OK`（有效）/ `PCF8563 VL!`（掉电失效，需重新授时）。
- RTC 内按 UTC 存时间，与固件现有 `crid_time` 基准一致；年份可表示 2000~2099（网页可授时到 2100，但 2100 年不会写入 RTC）。
- 串口日志关键字：`CN_C-RID_RTC`（探测/读写）与 `CN_C-RID_TIME`（恢复/校准）。没接模块只会打印一行
  `未检测到 PCF8563 ... 继续无 RTC 运行`，其余功能不受影响。

## 屏幕（显示模块）参数

下面这些是**当前固件里写死的**屏幕参数，换屏前请逐项对照，不然很可能点不亮或者花屏。

| 项目 | 参数 |
|---|---|
| 模块 | 3.2" 8 pin SPI 排针模块，丝印 `GMT032-8P-SPI`（卖家资料里也写作 `GMT320-8P`） |
| 面板类型 | IPS，**常白**（normally white），无触摸、无 TE/VSYNC 引脚 |
| 物理分辨率 | **240 × 320** 竖屏；固件固定按 **320 × 240 横屏**使用 |
| 驱动 IC | **ST7789**（ST7789V / ST7789VW 均可），初始化序列取自卖家附带的 C51 demo |
| 接口 | 4 线 SPI：SCL / SDI(MOSI) / CS / DC(A0) + RESET + BL，**只写、无 MISO** |
| SPI 时序 | **Mode 0**（CPOL=0, CPHA=0），**8 MHz**（4 MHz 为兜底档），CS 由软件手动拉低覆盖整段命令/像素流 |
| 像素格式 | **RGB565**，每像素 2 字节，**高字节先发**；驱动在 `stage[]` 里做字节交换 |
| 初始化关键值 | `0x3A = 0x05`（16bpp）、MADCTL `0x36 = 0x60` 横屏 / `0x00` 竖屏、末尾 `0x21` 开反显 |
| GRAM 偏移 | `LCD_OFS_X = 0`、`LCD_OFS_Y = 0`（240×320 面板不需要偏移） |
| 反显处理 | 面板常白，控制器再发 `0x21`，同时数据在软件里异或 `0xFFFF`（`LCD_INVERT_DATA 1`）两边抵消 |
| 刷新方式 | 无 TE 同步，靠局部刷新 + 8 MHz 减少撕裂 |
| 背光 | 白光 LED 串，3V3 供电 **约 90–95 mA**，BL 走 GPIO23 + S8050 低边开关；PWM 5 kHz / 12 bit，UI 暴露 **0% / 10% / 100%** 三档（0% = 背光全关） |

背光电流不小，**必须用三极管驱动**，直连 GPIO 会烧引脚；驱动只给 0% / 10% / 100% 三档，是因为中间占空比会让 90 mA 的脉冲去调制 3V3，屏上出现横向水波纹。

### 换屏要改哪里

驱动里留了全套编译开关，绝大多数情况**不用改代码，加 `-D` 就行**（也可直接改宏再重编）：

| 现象 | 原因 | 改法 |
|---|---|---|
| 全黑或全白，一点图形都没有 | 不是 ST7789，初始化序列不对 | 编译加 `-DLCD_CTRL_ILI9341=1`；其它 IC（ST7796 / ILI9488 / GC9A01）要自己写 `lcd_init()` 的分支 |
| 图像整体平移 N 像素，边上出现彩条或回绕 | 面板可见区在 GRAM 里的起点不同 | 改 `LCD_OFS_X` / `LCD_OFS_Y`（如 240×240 方屏要 `-DLCD_OFS_Y=80`） |
| 黑底变白底、UI 一片惨白 | 面板常黑/常白与当前设置相反 | `-DLCD_INVERT_DATA=0`，并把 init 末尾 `0x21` 改成 `0x20` |
| 红蓝互换 | 面板是 BGR 排布 | MADCTL 加 `0x08`：横屏 `0x60 → 0x68`，竖屏 `0x00 → 0x08` |
| 画面镜像，或横竖屏方向搞反 | MADCTL 旋转位不对 | 改 `LCD_MADCTL_LAND` / `LCD_MADCTL_PORT`（MX/MY/MV 三位组合） |
| 花屏、雪花、随机竖线 | SPI 太快或杜邦线太长、共地不良 | `-DLCD_SPI_HZ=4000000`；缩短排线、就近加 100 nF |
| 完全无反应 | SCL/SDI 或 RES/AO 这两对相邻针接反 | 先用 `-DLCD_SWAP_SCL_SDI=1` / `-DLCD_SWAP_DC_RST=1` 软件验证，再改线 |
| 能显示但文字/布局错位 | UI 坐标是按 320×240 写死的 | 改 `common/panel/panel_draw.h` 的 `PANEL_W` / `PANEL_H`，再逐个核对 `rid/main/crid_lcd.c`、`launcher/main/main.c`、`sdr/` 的 `ui.c` 里写死的行高、标题栏 22 px、列 x 坐标 |

换屏前建议先把 `LCD_SELFTEST` 设为 1 重编一次：它会依次刷红/绿/蓝/白/黑满屏，再画一圈 1 px 边框。边框四边都贴住屏幕边缘，说明总线、窗口、MADCTL 三项都对；边框被切掉或回绕，就直接调 offset。

**其它尺寸能不能用**：

- **240×320 任何尺寸**（2.0" / 2.4" / 2.8" / 3.2"）——只要 IC 是 ST7789、8 pin SPI，**直接换，代码不用动**，只是可视面积变大变小。
- **240×240 方屏**——要加 `LCD_OFS_Y=80`，另外 UI 按 240 高排的版会挤，得手工调坐标。
- **320×480 / 240×320 以外的分辨率**（ST7796、ILI9488 等）——**不能直接用**：要写新的 init 序列，并且整套 UI 布局（行数、字号、列宽）都得重排。

### 驱动文件在哪

同一个驱动有**两份拷贝**，改参数时两份都要改，否则会出现「菜单正常、进了 SDR 就花屏」这种怪现象：

| 文件 | 谁在用 | 引脚定义 |
|---|---|---|
| `common/panel/st7789.c` | launcher、C-RID | `common/panel/board.h`（C5 → `board_c5_lcd.h`，S3 → `board_s3.h`） |
| `sdr/main/local_ui/st7789.c` | SDR 固件 | `sdr/main/local_ui/board_c5_lcd.h` |

`st7789.c` 顶部集中放着 `LCD_SPI_HZ`、`LCD_OFS_X/Y`、`LCD_INVERT_DATA`、`LCD_MADCTL_LAND/PORT`、`LCD_CTRL_ILI9341`、`LCD_SWAP_*`、`LCD_SELFTEST`，全部带 `#ifndef`，所以命令行 `-D` 覆盖比改源码更安全。

## 按键用法

| 场景 | 按键 |
|---|---|
| 开机菜单 | `←` 或 `B` = 进 SDR；`→` 或 `M` = 进 C-RID；`R` = 切背光（100% → 10% → 0% 循环，0% 为关背光）；`← + →` 同时按 = 切换全局静音；右上角显示本地时间（与 C-RID 标题栏同时钟位置），右下角显示 Flash 容量；静音时时钟左侧显示静音图标 |
| 无屏核心板 | 开机 **5 秒内**按板载 BOOT（C5 GPIO28 / S3 GPIO0）进入无屏选择：每按一次在两个固件间切换，板载 RGB（C5 GPIO27 / S3 GPIO48）闪 2 下，**红色 = SDR 频谱，蓝色 = C-RID**；最后一次按键 **5 秒后自动启动**。不按 BOOT 则一直停在菜单，不影响带屏设备 |
| SDR 固件 | 原有全部操作不变：`←/→` 走信道，`B` 切频段，`M` 切模式，`R` 短按转屏 / 长按 **5 秒**恢复出厂 |
| SDR 固件 | 组合键：`B + ←/→` 调上限、`M + ←/→` 调下限、`R + ←/→` 调背光（右键变亮、左键变暗，0% / 10% / 100% 到头停住）、`← + →` 同时静音（全局静音：与开机菜单 / C-RID 共用同一状态，所有界面一致生效，开机延续） |
| SDR 固件 | **新增**：`B + M` 同时按住 1.5 秒 → 回开机菜单 |
| C-RID 固件 | `←/→` 翻显示页（状态 / 目标 / **雷达** / 关于 / **配置**）；目标页 `M + ←/→` 或 `B + ←/→` 翻航迹；**目标页点按 `M` 或 `B` 进入该目标详情页**（12 行大字：MAC / RSSI+信道 / 协议 / 报文数+时效 / UAS ID / 机型 / 操作员 / 坐标 / 高度+AGL / 速度+航向 / 状态+UA 类型 / 飞手位置；标签固定不动、只刷数值），详情页 `←/→` 切换目标、再点按 `M` 或 `B` 返回列表；`R + ←/→` 调背光（右键变亮、左键变暗，0% / 10% / 100% 到头停住）；`← + →` 同时静音（全局静音：与开机菜单 / SDR 共用同一状态，所有界面一致生效，开机延续） |
| C-RID 固件 | **雷达页**：固定上北下南，原点为手机上报的自身坐标；`B` / `M` 点按切量程（自动 / 200m / 500m / 1km / 2km / 5km，档位存 NVS），`B + ←/→` 或 `M + ←/→` 选目标；右侧显示量程、GPS 精度、在线数，以及选中目标的距离 / 方位 / 高度；手机断开后沿用最后一次定位继续绘点（状态显示 `GPS LAST 12s`），从未上报时目标按固定槽位显示在中心附近（`NO SELF POS`） |
| C-RID 固件 | **配置页**：列表态 `←/→` 选项目、点按 `B` 进 EDIT 页；**EDIT 页编辑完态**：点按 `B` 切下一项，字符串项（UAS ID / 机型名 / 操作员 ID）用 `←/→` 移动字符光标、数值项用 `←/→` 直接改值，长按 `B` 1 秒进改值态；**改值态**：`←/→` 改当前字符/数值、字符串项点按 `B` 移下一字符、`M` 退回编辑完态；列表态或编辑完态按 `M` = 保存全部并立即生效、退回状态页；12 项含收发模式、标准、频段、信道、UAS ID、机型名、操作员 ID、经纬度、海拔、速度、广播间隔 |
| C-RID 固件 | **新增**：`B + M` 同时按住 1.5 秒 → 回开机菜单（配置页里相当于放弃未保存的修改）；`R` 点按仅蜂鸣、长按无功能 |

**静音是全局的**：三套固件（开机菜单 / SDR / C-RID）共用同一个静音状态（NVS 命名空间 `crid` 键 `mute`），任意一处按 `← + →` 或 `←/→` 组合切换后，另外两套固件和所有提示音都同步生效，重启后保持。静音时**所有**蜂鸣一律关闭——开机音、选固件音、按键/切频/切模式音、背光提示、长按恢复出厂的提示音、RX 扫描提示音，以及正在响的那一声都会立刻停掉，没有任何特殊提示音绕过静音；长按 `R` 恢复出厂也不会取消全局静音。

静音状态在屏幕上有图标提示：C-RID 在标题栏时钟左侧、开机菜单在标题与时钟之间显示「喇叭 + 叉号」图标（所有页面常驻，切换时立即更新）；SDR 在顶栏第一行时钟左侧显示同款静音图标，并在第一行右侧显示本地时间 `HH:MM`（开机读 PCF8563，没接 RTC 时显示 `--:--`）。

C-RID 的网页配置入口（`https://192.168.4.1`）和 BLE 数据通道完全保留，TFT 只是多一路本地显示；连接方式见上面的「配套客户端」。

## 接收声光提示（蜂鸣器 / WS2812 LED）

C-RID 接收模式下，每个 1 秒刷新周期内只要解码到**新报文**，就按最近 2 秒内仍在刷新的目标数提示：**1 架响 1 声、2 架 2 声、3 架及以上响 3 声**；板载 WS2812 同步闪相同次数（绿色，每声/每下 60 ms）。目标停发后提示随之停止。

- 网页（`https://192.168.4.1`）接收模式的「**声光提示（收到无人机信号）**」卡片可分别设置：
  - **蜂鸣器开关**：就是三套固件共用的**全局静音**（NVS 中 `crid/mute`），网页关闭后 LCD 标题栏的静音图标同步亮起，launcher / SDR 也一并静音；面板 `←+→` 切换静音后网页开关同样跟着变。
  - **蜂鸣器针脚**：网页**下拉选择**（`不驱动（-1）` 或本芯片可用 GPIO，括号内标注板载默认 / 占用情况），默认 GPIO25（`buzzer_set_pin()` 运行时热切换）。
  - **LED 开关 / 针脚**：同样下拉选择，默认 C5 = GPIO27、S3 = GPIO48（板载 WS2812，RMT 单总线）。
  - 保存后立即生效并写入 NVS（配置升到 v7，旧存档自动迁移）；「恢复初始」恢复默认开关和针脚；蜂鸣器与 LED 启用时不能选同一针脚。
  - 下拉列表只列出本芯片可用作输出的 GPIO（已排除 Flash/PSRAM、USB、UART0、strapping 等保留脚），并标注「屏幕占用 / 按键占用 / RTC I2C 占用 / BOOT 键 / 板载默认」；API 另返回 `buzzer_pin_choices`、`led_pin_choices` 供页面生成选项。
- **带屏自动关 LED**：launcher 用**屏幕菜单**（按面板 `←` / `→` / `B` / `M` 键）选定固件时，会往共享 NVS（`dualboot/panel`）写「有屏」标记；C-RID 启动读到后自动把 `led_en` 置 0 并保存，之后 LED 提示不再亮（可在网页重新开启）。开机按 BOOT 键的**无屏选择流程**不写这个标记，LED 保持开启。
- `/api/config` 新增 `buzzer_en`、`buzzer_pin`、`led_en`、`led_pin` 四个字段；串口日志关键字 `CN_C-RID_ALERT`。
- 默认值宏在 `rid/main/crid_alert.h` 顶部（`CRID_ALERT_DEFAULT_BUZZER_PIN` / `CRID_ALERT_DEFAULT_LED_PIN`）。

## 分区布局（16 MB Flash）

| 分区 | 类型 | 偏移 | 大小 | 内容 |
|---|---|---|---|---|
| factory | app | `0x20000` | 1 MB | launcher 菜单 |
| sdr | app/ota_0 | `0x120000` | 2 MB | SDR 固件 |
| rid_a | app/ota_1 | `0x320000` | 3 MB | C-RID 固件 A |
| rid_b | app/ota_2 | `0x620000` | 3 MB | C-RID 固件 B（网页 OTA 目标） |
| ridlog | data/0x40 | `0x920000` | 4 MB | C-RID 接收轨迹 |
| nvs / phy_init / otadata | data | `0x9000` 起 | — | 配置 / 射频校准 / 启动槽 |

**为什么每次开机都能回到菜单**：launcher 放在 `factory`；被选中的固件启动后立刻调用
`esp_ota_set_boot_partition(factory)`，在 ESP-IDF 里这等价于擦空 `otadata`，
于是下一次冷启动 bootloader 又去启动 factory。详见 `docs/ARCHITECTURE.md`。

## 构建与烧录

**不想自己编译**：到 [Releases](https://github.com/sd1471123/esp32c5-sdr-rid-dualboot/releases) 下现成的镜像，一条命令烧完（会清空 NVS）：

```bash
python -m esptool --chip esp32c5 -p COM5 -b 460800 \
    write_flash 0x0 esp32c5-sdr-rid-dualboot-v1.0.0-full-16mb.bin
```

同一页的 `...-parts.zip` 里是分体 bin 和一张 `FLASH.txt` 地址表，只想更新 C-RID 或想保留 NVS 设置时用；`SHA256SUMS.txt` 是校验和。

自己编译需要 ESP-IDF **6.x**（本机为 `D:\esp-idf-v6.1`），且已装好 C5 工具链。脚本会自动剥离 MSYS 的
`MSYSTEM` 变量，所以可以直接从 Git Bash 跑。

```bash
# Git Bash：先设好 IDF_PATH / IDF_PYTHON_ENV_PATH，或先 source ESP-IDF 的 export.sh
bash tools/build_all.sh
bash tools/flash_all.sh -p COM6          # 整片烧录，会清 NVS
python tools/package_release.py --version v1.0.0   # 出发布包：整片镜像 + 分体 zip + 校验和
```

PowerShell：

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_all.ps1
powershell -ExecutionPolicy Bypass -File tools\flash_all.ps1 -p COM6
```

烧录地址（C5 的 bootloader 在 **0x2000**，不是 0x0）：

```
0x2000   out/bootloader.bin
0x8000   out/partition-table.bin
0x10000  out/ota_data_initial.bin     # 空的 otadata，保证开机进菜单
0x20000  out/launcher.bin
0x120000 out/sdr.bin
0x320000 out/rid_a.bin
0x620000 out/rid_b.bin
```

本机已用 ESP-IDF 6.1 实际编译通过三个工程：launcher `0x39420`、SDR `0xd85d0`、
RID `0x1b64e0` 字节（加雷达页后增大）。RID 构建末尾会出现一条
`Part 'factory' 0/0 @ 0x20000 size 0x100000 (overflow ...)` 警告——那是共用分区表里
1 MB 的 launcher 槽装不下 RID 镜像，**是预期的**：RID 只会烧进 3 MB 的 `rid_a` / `rid_b`，
不影响使用。

**ESP32-S3**：launcher 与 C-RID 可以用 `idf.py set-target esp32s3` 直接编译，板级引脚集中在
`common/panel/board_s3.h`（BOOT=GPIO0、RGB=GPIO48，LCD 与 C5 相同）。SDR 固件目前只在 C5 上验证过，
S3 分支属于实验性，未做发布承诺。

## 各工程改了什么

**launcher（新建）**
- 复用 sdr tft 分支的 `st7789.c` / `buttons.c` / `buzzer.c` / 字库，接线一字不改。
- 画两行大字菜单，按左/右键设置启动分区后重启。

**sdr/**
- `sdkconfig.defaults.esp32c5`：2 MB → 16 MB Flash，指向合并分区表，打开回滚。
- `main/families/c5_c6_c61/receiver.c`：启动时确认 OTA 状态并把启动目标还给 launcher。
- `main/local_ui/ui.c`：新增 B+M 长按回菜单；其余 UI 逻辑未动。
- 根目录 CMake 增加 `../common/dualboot` 组件。

**rid/**
- `sdkconfig.defaults` / 分区表：指向合并分区表。
- `main/crid_ota.c`：网页 OTA 的写入目标从“自动轮换三个 ota 槽”改为**只在 rid_a / rid_b 之间轮换**，
  避免 OTA 把 SDR 固件覆盖掉。
- `main/crid-sim.c`：启动确认 OTA 状态 + 交还启动目标；启动本地 TFT 任务。
- `main/crid_lcd.c`（新增）：五页本地显示（状态 / 接收目标 / **雷达** / 关于 / **配置**）；雷达页用同心圈按方位画目标，量程自动或 B/M 手动、档位存 NVS；配置页用按键改 12 项参数并保存到 NVS，保存后复用网页那套逻辑重建 AP / 应用收发开关，立即生效。
- `main/crid_web.c`：新增 `GET /api/selfpos?lat=&lon=&acc=`（只存 RAM，不写 NVS），网页接收监测卡片新增“使用手机定位”按钮，定时上报手机坐标。
- 根目录 CMake 增加 `../common/panel` 与 `../common/dualboot` 组件。

## 版本历史

### v1.0.0 — 本地时钟 / 接收声光提示 / 经典 5×7 界面

- **PCF8563T 外部 RTC（可选）**：C5 用 GPIO3/26、S3 用 GPIO15/16；launcher / SDR / C-RID 三套固件上电读取，开机菜单右上、SDR 顶栏第一行右侧、C-RID 标题栏显示本地时间 `HH:MM`（未接 RTC 显示 `--:--`）；C-RID 网页授时同时写回 RTC 并保存手机时区偏移。
- **C-RID 接收声光提示**：接收模式下每个 1 秒刷新周期内只要解码到新报文，就按最近 2 秒内仍在刷新的目标数提示——1 架响 1 声、2 架 2 声、3 架及以上响 3 声；板载 WS2812 同步闪相同次数（绿色，每声/每下 60 ms）。网页「**声光提示（收到无人机信号）**」卡片（仅接收模式显示）可分别开关蜂鸣器 / LED 并从下拉列表选择针脚（`不驱动（-1）` 或本芯片可用 GPIO，排除 Flash/PSRAM、USB、UART0、strapping 等保留脚，标注板载默认 / 屏幕 / 按键 / RTC / BOOT 占用）；蜂鸣器开关与三套固件共用的**全局静音**双向同步；保存热生效并写入 NVS（配置升 v7，旧存档自动迁移）。
- **带屏自动关 LED**：launcher 用屏幕菜单（按面板 `←` / `→` / `B` / `M` 键）选定固件时往共享 NVS（`dualboot/panel`）写有屏标记，C-RID 启动读到后自动关闭 LED 提示并保存；开机按 BOOT 键的无屏选择流程不触发，LED 保持开启。
- **全局静音**：三套固件共用同一状态（NVS `crid/mute`），任意界面按 `← + →` 或在 C-RID 网页关闭蜂鸣器后，三套固件与所有提示音统一静音；静音时 C-RID 标题栏时钟左侧、开机菜单、SDR 顶栏显示静音图标。
- **字体与界面统一**：三套固件全部改用经典 5×7 字体（含时钟、`16MB` 标识、卡片标题、SDR 顶栏与选择固件时一闪而过的 BOOTING 过渡页），不再使用 7×12 字体。
- **亮度与按键**：预设改为 `100% / 10% / 0%`；`R + ←/→` 改为左暗右亮并在端点停住，不再循环。
- **开机菜单 / C-RID 顶栏**：开机菜单时钟移到右上角、`16MB` 移到右下角；C-RID 顶栏时钟 5×7×2 居右并带静音图标。
- **SDR 本地 UI**：顶栏改双行 5×7 单倍显示，加入本地时钟与静音图标；信号活动率所有持续高占用条统一标红（此前仅首个告警源）；修复选择 SDR 后卡在 BOOTING 页的问题（启动读完 RTC 后释放 I2C 占用、缩小前景文字缓冲）；FFT 窗函数表改为启动时堆分配，避免 C5 SRAM 保护段溢出；新增信道占用统计、30 秒 ALERT 横幅、FPV 抗突发推荐（v0.0.7）。
- **ESP32-S3 支持**：launcher 与 C-RID 可用 `set-target esp32s3` 编译，板级引脚集中在 `board.h`；S3 上 BOOT 与面板 LEFT 同脚时优先无屏选择；SDR 启动后交还 launcher 并把可调范围收到 2800 MHz。
- **兼容性**：分区表、BLE / HTTPS 接口、ridlog 记录格式（64 B/条）均未变，可直接覆盖升级；C-RID 旧配置（v1~v6）自动沿用默认声光设置。

### v0.0.6 — TFT 历史记录页 + 内置网页切换高德地图

- **TFT 历史记录页**：C-RID 新增 HISTORY 页（排在雷达页之后），从 ridlog 读取已保存的目标摘要，显示 MAC、UAS ID、记录条数、首末记录时间与最后位置/高度；最多 16 个目标，`M+LR` 切换选中、`B/M` 查看详情、`LR` 翻页，详情页里 `LR` 直接切上/下一条。
- **方向无效值**：OpenDroneID 规范里的 361°（方向未知/无效）不再原样显示，TFT 与内置网页统一显示 `--`。
- **RID 内置网页地图换成高德**：发射端选点、接收端实时地图与历史轨迹回放全部改用高德 Web JS API；设备配置、RID 报文与日志仍为 WGS-84，只在地图显示前转 GCJ-02，选点写回时反转，纠偏值不会进入广播参数。
- 手机无外网或高德 Key 不可用时，接收端仍退回内置 canvas 离线网格；TFT 雷达页与蜂鸣提示不受影响。
- **固件与网页代码**：与 [esp32-ChinaRemoteID_Scan_Sim](https://github.com/sd1471123/esp32-ChinaRemoteID_Scan_Sim) 的网页 RID 代码保持同步。
- **Android 客户端不在本仓库维护**：仍以 `esp32-ChinaRemoteID_Scan_Sim` 的 `android/` 为准（已切高德 SDK 并支持无目标时显示手机自身位置）；本仓库 `rid/android/` 是早期历史快照。

### v0.0.5 — 记录默认开启 / 搜索稳定性 / 轨迹查全

- **记录默认开启**：NVS 里没有该键时默认记录，新机或擦除后上电就开始写，不用先去网页拨开关；启动日志会打印 `记录开关=开/关`。
- **搜索稳定性**：解析改为「先解码成功才建槽」，带 RID OUI 却解不出内容的帧不再长期占用槽位（它的 `last_seen` 会被一直刷新，30 分钟回收永远轮不到）；槽位 8 → 12，表满时优先顶掉离线最久的项，在线目标不动。
- **轨迹查询扫满整圈**：去掉写死的最新 6000 条回扫窗口（约 1 小时前的记录就查不到了），改为按扇区整块读 + 缓存，`matched` 由整圈命中数得出；内置网页的轨迹分页同时去掉「最多 10 页」限制。
- **接口稳定性**：`/api/rx` 增加 8 KB 堆兜底与 cJSON 空指针保护（槽位加到 12 后满目标会撑爆 C5 约 30 KB 的空闲堆），httpd 栈 4096 → 8192。
- **升级兼容**：分区表、ridlog 记录格式（64 B/条）均未变，可直接覆盖升级。

### v0.0.4 — 无屏 BOOT 键切换 + 物料说明

- **无屏切换**：不接屏幕的核心板，开机 5 秒内按板载 BOOT（GPIO28）进入无屏选择；每按一次在 SDR / C-RID 之间切换，板载 WS2812（GPIO27）红 / 蓝闪 2 次提示；最后一次按键 5 秒后自动启动。
- **兼容带屏设备**：不按 BOOT 仍停在双固件菜单，原 5 键逻辑不变；实测复位后连续 12 秒无操作不会误触发。
- **状态灯驱动**：launcher 新增 RMT 驱动的 WS2812 控制（`launcher/main/status_led.c`），与 SDR 固件里的实现同源。
- **文档**：README 新增物料清单（DZQJ ESP32-C5 开发板 ¥35、三创优视 3.2" ST7789 SPI 屏 ¥30）和无屏使用说明。
- **兼容性**：分区表、BLE 帧、NVS 命名空间均未变；已有设备只需更新 `0x20000` 的 launcher。

### v0.0.3 — 本地 TFT 雷达页 + 手机定位

- **雷达页**：C-RID 新增第 3 页，用四圈同心圆按方位显示扫到的目标；固定上北下南（设备无陀螺仪），原点为手机上报的自身坐标。在线绿、选中琥珀、离线灰；右侧显示量程、GPS 精度、在线数与选中目标的距离 / 方位 / 高度，无坐标目标单独计数。
- **定位保持**（2026-11-26 覆盖更新）：手机断开或超时后不再清空光点，沿用最后一次定位继续绘制，状态显示 `GPS LAST 12s`；从未收到定位时，有经纬度的目标按 8 个固定槽位显示在中心附近，右侧提示 `NO SELF POS`，不再是一片空白。
- **量程**：自动档按最远目标在 200m / 500m / 1km / 2km / 5km 之间带滞回切换，`B` / `M` 可手动覆盖并记忆到 NVS；手动量程装不下的目标贴外圈显示。
- **自身坐标**：新增 `GET /api/selfpos?lat=&lon=&acc=`，手机通过热点或 BLE 上报；坐标只在 RAM，不写 NVS、不动发射配置。网页接收卡片新增“使用手机定位”，Android 客户端连接后自动上报。
- **Android 2.0.4**：连接后自动开启手机定位并每约 4 秒上报一次；权限弹窗支持只给模糊定位。
- **兼容性**：分区表、BLE 帧、ridlog 记录格式均未变；只更新 C-RID 时按 `0x320000` / `0x620000` 烧两个槽即可保留 NVS 设置。

### v0.0.2 — RX 扫描蜂鸣提示

- **C-RID 同步上游**：接收模式上电改为**全量回扫**轨迹日志（原来只回扫最近 512 条，导致重启后轨迹列表条数归零、超过 512 条被截断）；轨迹详情页新增返回栏；Android 客户端机型按序列号前缀显示、新增 `ModelNames.kt` 机型表与测试预设（带 `-?-` 标记）。
- **RX 扫描蜂鸣提示**：接收模式扫到无人机时，板载蜂鸣器按当前在线目标数提示——1 架响 1 声、2 架响 2 声、3 架及以上响 3 声；跟随 1 秒刷新节奏（与网页 `/api/rx`、本地屏目标页一致），且只有该轮真的收到新报文才响，目标停发后提示随即停止。静音开关照常生效。固件侧实现，网页 / 本地屏都可听到。
- **构建**：三套固件统一用 ESP-IDF v6.1 编译（v6.1.1 补丁版会使 SDR 的 BSS 超出 `sram_guard.ld` 安全线约 200 B，故固定用 v6.1）。
- **兼容性**：分区表、BLE 帧、ridlog 记录格式均未变；只更新 C-RID 时按 `0x320000` / `0x620000` 烧两个槽即可保留 NVS 设置。

### v0.0.1 — 首次发布

三套固件（开机菜单 / SDR 频谱仪 / C-RID）合入一个 16 MB 镜像，开机按键二选一。

## 已知边界

- 两套固件**从不同时运行**；RID 的 Wi-Fi/BLE 与 SDR 的射频/PHY 不会互相抢资源。
- NVS 共用一个分区，但命名空间不同（`sdr_ui` / `crid` / `cridlog`），设置互不覆盖。
- 从网页 OTA 升级 C-RID 时，上传的必须是 `rid/` 工程产出的 `remoteid_scanner.bin`；
  升级后重启会先回到开机菜单（这正是“每次开机选择”的预期行为）。
- SDR 原仓库自带的 `flash.sh` / `merge_full.py` 是单固件 2 MB 布局用的，**不要再使用**，
  请用 `tools/` 下的新脚本。
- 背光电流和长杜邦线导致 8 MHz SPI 不稳的问题与上游相同；需要时可把 `st7789.c` 的
  `LCD_SPI_HZ` 降到 4 MHz 重新编译。

## 来源与许可

本仓库是把两套既有固件合并成"一次烧录、开机二选一"的整合工程，**不是从零重写**，
上游代码的版权与许可是这份工作成立的前提：

| 目录 | 来源 | 许可证 |
|---|---|---|
| `sdr/` | [sd1471123/esp-sdr](https://github.com/sd1471123/esp-sdr) 的 `tft` 分支，commit `c7288b0` | GPL-3.0 |
| `sdr/components/esp-dsp` | [espressif/esp-dsp](https://github.com/espressif/esp-dsp)（vendored，随仓库一起分发，不需要联网取子模块） | Apache-2.0 |
| `rid/` | [sd1471123/esp32-ChinaRemoteID_Scan_Sim](https://github.com/sd1471123/esp32-ChinaRemoteID_Scan_Sim)，commit `5c50d79` | MIT（原始声明保留在 `rid/LICENSE`） |
| `launcher/`、`common/`、`tools/`、`partitions/`、`docs/` | 本工程新增（开机菜单、共用面板驱动、双启动切换、构建脚本） | GPL-3.0 |

因为 `sdr/` 是 GPL-3.0 代码的衍生作品，**整个仓库按 GPL-3.0 分发**（根目录 `LICENSE`）。
MIT 的 `rid/` 代码可以并入 GPL-3.0 的组合作品，方向是兼容的；反过来不成立，所以不能整体改成 MIT。

上游各文件的版权头一律保留未改。如果你把本项目再分发或二次开发，请同样遵守 GPL-3.0
（提供对应源码、保留声明、衍生作品同样开源）。

## Star History

<a href="https://www.star-history.com/?repos=sd1471123%2Fesp32c5-sdr-rid-dualboot&type=date&legend=top-left">
 <picture>
   <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/chart?repos=sd1471123/esp32c5-sdr-rid-dualboot&type=date&theme=dark&legend=top-left" />
   <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/chart?repos=sd1471123/esp32c5-sdr-rid-dualboot&type=date&legend=top-left" />
   <img alt="Star History Chart" src="https://api.star-history.com/chart?repos=sd1471123/esp32c5-sdr-rid-dualboot&type=date&legend=top-left" />
 </picture>
</a>

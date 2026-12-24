## v1.0.0 — 本地时钟 / 接收声光提示 / 经典 5×7 界面

### 固件

- **PCF8563T 外部 RTC（可选）**：C5 用 GPIO3/26、S3 用 GPIO15/16；launcher / SDR / C-RID 上电读取，开机菜单、SDR 顶栏、C-RID 标题栏显示本地时间 `HH:MM`；C-RID 网页授时写回 RTC 并保存手机时区偏移。
- **C-RID 接收声光提示**：收到无人机信号时按在线目标数 1/2/3 声并让板载 WS2812 同步闪 1/2/3 下（绿色，每声/每下 60 ms）；网页「声光提示」卡片可分别开关蜂鸣器 / LED 并从下拉列表选择针脚（默认蜂鸣器 GPIO25；LED 为 C5 GPIO27、S3 GPIO48），保存热生效并写入 NVS（配置升 v7，旧存档自动迁移）；从 launcher 屏幕菜单进入 C-RID 时自动关闭 LED，无屏 BOOT 流程不触发。
- **全局静音**：launcher / SDR / C-RID 共用 NVS `crid/mute`，任意界面 `← + →` 或网页关闭蜂鸣器后三套固件统一生效并显示静音图标，所有提示音一律受控。
- **界面与字体**：全部改用经典 5×7 字体（含时钟、`16MB` 标识、卡片标题、SDR 顶栏与 BOOTING 过渡页）；亮度预设 100% / 10% / 0%，`R + ←/→` 左暗右亮并在端点停住；开机菜单时钟右上、`16MB` 右下；C-RID 顶栏时钟与静音图标；SDR 顶栏改双行并加入本地时钟 / 静音图标。
- **SDR**：信号活动率所有持续高占用条统一标红；修复进入 SDR 卡在 BOOTING 页；FFT 窗函数表改启动时堆分配；信道占用统计 / 30 秒 ALERT 横幅 / FPV 抗突发推荐（v0.0.7）。
- **ESP32-S3 支持**：launcher 与 C-RID 可用 `set-target esp32s3` 编译；S3 上 BOOT 与面板 LEFT 同脚时优先无屏选择；SDR 启动后交还 launcher 并把可调范围收到 2800 MHz。
- **兼容性**：分区表、BLE / HTTPS 接口、ridlog 记录格式（64 B/条）均未变，可直接覆盖升级；C-RID 旧配置（v1~v6）自动沿用默认声光设置。

### 烧录

- 整片镜像：`esp32c5-sdr-rid-dualboot-v1.0.0-full-16mb.bin`（会清空 NVS）。
- 分体包：`esp32c5-sdr-rid-dualboot-v1.0.0-parts.zip`（含 FLASH.txt 地址表，可只更新某个分区）。
- 校验和：`SHA256SUMS.txt`。

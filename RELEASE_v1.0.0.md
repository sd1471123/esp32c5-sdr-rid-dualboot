## v1.0.0 — 首个正式版：双固件重新构建 + RID 客户端同步

### 固件

- launcher / SDR / C-RID 三个固件按当前源码重新构建，功能与 v0.0.6 一致：
  TFT 历史记录页、TFT 雷达页、内置网页高德地图、无屏 BOOT 键切换。
- C-RID 固件保持 2.1.1，与 `esp32-ChinaRemoteID_Scan_Sim` 的网页与 RID 代码同步。
- 分区表、BLE / HTTPS 接口、ridlog 记录格式（64 B/条）均未变，可直接覆盖升级。

### RID 客户端快照（`rid/android/`）

- 历史轨迹容量条改为按字节计算（used / total）。
- 配置页接收模式隐藏「RID 标准」。
- 地图图例去掉多余前缀，在线数与未连接状态合并到底部同一行。
- 固件信息改走 `/api/ota/info`，蓝牙模式也能读取版本（OTA 上传仍需热点）。

### 烧录

- 整片镜像：`esp32c5-sdr-rid-dualboot-v1.0.0-full-16mb.bin`（会清空 NVS）。
- 分体包：`esp32c5-sdr-rid-dualboot-v1.0.0-parts.zip`（含 FLASH.txt 地址表，可只更新某个分区）。
- 校验和：`SHA256SUMS.txt`。

## v0.0.6 — RID 2.1.0：内置网页切换高德地图

### RID 固件（2.1.0）

- 发射端选点、接收端实时地图与历史轨迹回放全部改用高德 Web JS API。
- 设备配置、RID 广播与日志仍为 WGS-84；只在地图显示前转 GCJ-02，地图选点写回时反转，
  纠偏值不会写入广播参数。
- 手机无外网或高德 Key 不可用时，接收端仍退回内置 canvas 离线网格；TFT 雷达页与蜂鸣提示不受影响。
- 需要自备高德 **Web 端（JS API）** Key 与安全密钥，写在 `rid/main/crid_web.c` 的 `PAGE_HTML` 头部。

### Android 客户端

- 本项目的 App 仍以 [esp32-ChinaRemoteID_Scan_Sim](https://github.com/sd1471123/esp32-ChinaRemoteID_Scan_Sim)
  的 `android/` 为准，当前 v2.2.0：已切高德 SDK，并支持无无人机目标时显示手机自身位置。
- 本仓库 `rid/android/` 是 v2.0.4 的历史快照，不再单独维护；README 已说明。

### 兼容性

- 分区表、BLE / HTTPS 接口、RID 报文格式与 ridlog 记录格式（64 B/条）均未变，可直接覆盖 RID 分区。

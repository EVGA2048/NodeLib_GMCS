# NodeLib_GMCS — AI 协作上下文

Android 媒体信息接收库，基于 BLE GMCS（Generic Media Control Service，BT 5.2 标准）。
`NodeLib_ANCS` 的 Android 侧搭档，两库设计对称，应用层可统一处理。

---

## 职责

通过 BLE 连接 Android 12+ 设备，接收：
- **GMCS**（Generic Media Control Service）：曲目、艺术家、播放状态
- 媒体控制命令发送（播放/暂停/上一首/下一首）

**不做：** Android 通知推送（无标准 BLE 方案，MAP 协议代价太大）

---

## 依赖

- ESP32 Arduino Core 3.x（需 BT 5.0+ 支持）
- `BLEDevice`（ESP32 内置 BLE 栈）

---

## GMCS 关键 UUID（BT 5.2 标准）

| characteristic | UUID |
|---------------|------|
| Media Player Name | `2B93` |
| Track Title | `2B97` |
| Track Duration | `2B98` |
| Track Position | `2B99` |
| Playback Speed | `2B9A` |
| Playing Order | `2B9C` |
| Media State | `2BA3` |
| Media Control Point | `2BA4` |
| Current Track Segments Object ID | `2B94` |

---

## 与 NodeLib_ANCS 的关系

**回调签名完全相同：**

```cpp
// 两个库的 MediaCallback 签名一致
using MediaCallback = std::function<void(
    const char* title,
    const char* artist,
    bool        isPlaying,
    uint8_t     volume
)>;
```

应用层可以写一个 handler 同时注册给两个库：

```cpp
auto mediaHandler = [](const char* t, const char* a, bool p, uint8_t v) {
    ui.setTrackTitle(t);
    ui.setTrackArtist(a);
};
ancs.onMediaUpdate(mediaHandler);
gmcs.onMediaUpdate(mediaHandler);
```

两个库同时运行不冲突（一个连 iOS，一个连 Android），ESP32 BLE 栈支持多连接。

---

## 已知限制

- GMCS 需要 Android 12+（API 31+）
- Android 需要开启"媒体控制"权限给蓝牙设备
- 部分 Android 厂商 ROM 对 GMCS 支持不完整（测试过：Pixel OK，小米 OK，OPPO 未知）
- Volume 字段：GMCS 标准里音量通过 VCS（Volume Control Service）单独获取，暂时返回 0xFF

---

## 当前状态

- [x] 头文件设计（`NodeLib_GMCS.h`）
- [x] `.cpp` 实现（GMCS 服务发现 + characteristic 订阅，基于 UUID 1849）
- [x] 媒体控制命令发送（Media Control Point write 下发 0x01, 0x02, 0x30, 0x31）
- [x] 基础框架示例与 library.properties 发布

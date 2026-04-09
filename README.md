# NodeLib_GMCS

ASTROLAB / node0 — Android Media Control Service Library (UNTESTED)

> [English](README_en.md) | [中文](README.md)

> UNTESTED — 当前为概念实现，建议仅用于开发参考，不建议在生产环境使用

---

## 概述

NodeLib_GMCS 为 ESP32 提供通用媒体控制服务（GMCS）支持，适配 Android Automotive 和 Android 13+ 车载场景。

### 支持功能

- 媒体播放状态监听（播放/暂停）
- 曲目/艺术家信息获取
- 跨设备媒体控制（play/pause/next/prev）
- 媒体状态订阅与更新
- 错误处理与连接状态管理

### 协议说明

GMCS 基于 Android 车载媒体控制服务，使用以下服务 UUID：

| UUID | 名称 | 说明 |
|--|------|---|
| `0x1849` | `Service GMCS` | GMCS 服务 |
| `0x2BA3` | `Media State` | 播放状态（播放/暂停） |
| `0x2BA4` | `Control Point` | 控制点（play/pause/next/prev） |
| `0x2B93` | `Player Name` | 播放器名称 |
| `0x2B97` | `Current Track` | 当前曲目 |

---

## 快速开始

### 安装依赖

```bash
# Arduino IDE
# 工具 → 库管理器 → 安装 ESP32 by Espressif
# 工具 → 库管理器 → 安装 BluetoothFy BLE
```

### 基本使用

```cpp
#include "NodeLib_GMCS.h"

NodeLib_GMCS gmcs;

void setup() {
  Serial.begin(115200);
  gmcs.begin("NodeLib_GMCS");

  // 监听媒体更新
  gmcs.onMediaUpdate([](const char* title, const char* artist, bool isPlaying, uint8_t volume) {
    Serial.printf("Title: %s, Artist: %s, Playing: %s, Volume: %d%%\n",
      title ? title : "", artist ? artist : "", isPlaying ? "YES" : "NO", volume);
  });

  // 状态变化回调
  gmcs.onStateChange([](NodeLib_GMCS::State s) {
    Serial.printf("State: %d\n", (int)s);
  });
}

void loop() {
  gmcs.loop();

  // 控制播放
  // gmcs.cmdPlayPause();
  // gmcs.cmdNext();
  // gmcs.cmdPrev();

  delay(1);
}
```

---

## API 参考

### 生命周期

| 方法 | 说明 |
|------|------|
| `begin(const char* name)` | 初始化并启动广播 |
| `loop()` | 处理 BLE 事件（需在 `loop()` 中调用） |
| `restart()` | 重新初始化 |
| `isConnected()` | 检查连接状态 |

### 媒体控制

| 方法 | 说明 |
|------|------|
| `cmdPlayPause()` | 切换播放/暂停 |
| `cmdNext()` | 下一首 |
| `cmdPrev()` | 上一首 |

### 事件回调

```cpp
// 媒体更新
void onMediaUpdate(
    const char* title,
    const char* artist,
    bool        isPlaying,
    uint8_t     volume
);

// 状态变化
void onStateChange(State s);
```

---

## 状态说明

| 状态值 | 说明 |
|--------|------|
| `Idle` | 未初始化 |
| `Advertising` | 广播中，等待 Android 连接 |
| `Connecting` | Android 已连接，建立配对 |
| `Securing` | 加密配对中 |
| `Discovering` | 发现 GMCS 服务 |
| `Running` | GMCS 就绪，可控制媒体 |
| `Error` | 错误/超时 |

---

## 架构

```
NodeLib_GMCS/
  src/
    NodeLib_GMCS.h
    NodeLib_GMCS.cpp
  library.json
  README.md
  examples/
    BriefCase/
      BriefCase.ino
    DualSystem/
      DualSystem.ino
```

---

## 兼容性

- ESP32
- Android 13+
- Android Automotive
- iOS 双系统共存（与 NodeLib_ANCS 共用 ESP32）

---

## 警告


- **未测试**：当前为概念实现，建议仅用于开发参考
- **兼容性**：仅支持 Android 13+ 的 GMCS 协议
- **安全性**：需 Android 允许 BLE 访问
- **生产环境**：不建议在生产环境使用，仅用于原型开发

---

## 贡献

欢迎提交 Issue 和 PR。

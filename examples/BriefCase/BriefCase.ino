/**
 * NodeLib_GMCS 示例：与 Android 汽车媒体系统对接
 * ASTROLAB / node0
 *
 * 连接流程：
 *   1. 启动 BLE 广播
 *   2. Android 连接后配对
 *   3. 发现 GMCS 服务并订阅
 *   4. 持续接收媒体信息
 */

#include "NodeLib_GMCS.h"
#include <Arduino.h>

NodeLib_GMCS gmcs;

void setup() {
    Serial.begin(115200);
    delay(100);

    // 初始化 GMCS 库
    gmcs.begin("NodeLib_GMCS");

    // 监听媒体信息更新
    gmcs.onMediaUpdate([](const char* title, const char* artist, bool playing, uint8_t volume) {
        Serial.printf("  Title: %s, Artist: %s, Playing: %s, Volume: %d%%\n",
            title ? title : "",
            artist ? artist : "",
            playing ? "yes" : "no",
            volume
        );
    });

    // 监听状态变化
    gmcs.onStateChange([](NodeLib_GMCS::State s) {
        Serial.printf("  State: %d\n", (int)s);
    });

    Serial.println("GMCS 已启动，等待 Android 连接...");
}

void loop() {
    gmcs.loop();

    // 媒体控制示例（向 Android 发送命令）
    // 当前播放/暂停
    // gmcs.cmdPlayPause();

    // 下一首
    // gmcs.cmdNext();

    // 上一首
    // gmcs.cmdPrev();

    delay(1);
}

/**
 * 编译说明：
 *   Arduino IDE → 工具 → 平台 → 添加 .ino 文件
 *   工具 → 库管理器 → 安装 ESP32 by Espressif
 *   工具 → 库管理器 → 安装 BluetoothFy BLE
 */

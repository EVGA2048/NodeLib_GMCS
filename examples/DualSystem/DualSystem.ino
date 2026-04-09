/**
 * NodeLib 多库共存示例：iOS ANCS + Android GMCS
 * ASTROLAB / node0
 *
 * 场景：同一台 ESP32 同时连接 iOS 和 Android 设备
 * - 连接 iOS 获取媒体状态（ANCS）
 * - 连接 Android 控制媒体（GMCS）
 */

#include "NodeLib_ANCS.h"
#include "NodeLib_GMCS.h"
#include <Arduino.h>

NodeLib_ANCS ancs;
NodeLib_GMCS gmcs;

// 全局媒体回调（统一处理）
bool g_isConnected = false;

void onMediaUpdate(
    const char* title,
    const char* artist,
    bool        isPlaying,
    uint8_t     volume
) {
    Serial.printf("Media: Title=%s, Artist=%s, Playing=%s, Volume=%d%%\n",
        title ? title : "",
        artist ? artist : "",
        isPlaying ? "YES" : "NO",
        volume
    );

    // 音量控制（仅支持 iOS）
    if (volume > 0 && g_isConnected) {
        // ancs.cmdSetVolume(volume); // 可选
    }
}

void onANCSError(const char* msg) {
    Serial.printf("ANCS error: %s\n", msg ? msg : "unknown");
    g_isConnected = false;
}

void onGMCSUpdate(
    const char* title,
    const char* artist,
    bool        isPlaying,
    uint8_t     volume
) {
    // 与 onMediaUpdate 共用同一个回调
    onMediaUpdate(title, artist, isPlaying, volume);
}

void onGMCSStateChange(NodeLib_GMCS::State s) {
    Serial.printf("GMCS state: %d\n", (int)s);
}

void setup() {
    Serial.begin(115200);
    delay(100);

    // === 初始化 ANCS ===
    ancs.begin("NodeLib");
    ancs.onMediaUpdate(onMediaUpdate);
    ancs.onError(onANCSError);

    // === 初始化 GMCS ===
    gmcs.begin("NodeLib_GMCS");
    gmcs.onMediaUpdate(onGMCSUpdate);
    gmcs.onStateChange(onGMCSStateChange);

    // === 启动回调 ===
    g_isConnected = true;
    Serial.println("就绪：可同时连接 iOS 和 Android");
}

void loop() {
    ancs.loop();
    gmcs.loop();

    // 媒体控制（GMCS）
    // gmcs.cmdPlayPause();
    // gmcs.cmdNext();
    // gmcs.cmdPrev();

    delay(1);
}

/**
 * 使用场景：
 *   - 车载屏幕（Android）播放音乐
 *   - 手机（iOS）作为备份播放源
 *   - 双系统容错切换
 */

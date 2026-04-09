/**
 * NodeLib_GMCS — Android 媒体控制库（BLE GMCS）
 * ASTROLAB / node0
 *
 * 获取 Android 12+ 设备的媒体信息（曲目、艺术家、播放状态）
 * 回调签名与 NodeLib_ANCS::onMediaUpdate 完全一致，可在应用层统一处理。
 *
 * 规范：NodeLib/CONVENTIONS.md
 */
#pragma once
#include <Arduino.h>
#include <functional>

#define NODELIB_GMCS_VERSION_MAJOR 1
#define NODELIB_GMCS_VERSION_MINOR 0
#define NODELIB_GMCS_VERSION_PATCH 0
#define NODELIB_GMCS_VERSION "1.0.0"

#ifndef NODELIB_DEBUG_LEVEL
  #define NODELIB_DEBUG_LEVEL 0
#endif

class NodeLib_GMCS {
public:
    enum class State : uint8_t {
        Idle,
        Advertising,
        Connecting,
        Securing,
        Discovering,
        Running,
        Error
    };

    // 与 NodeLib_ANCS 相同的回调签名，应用层可复用同一个 lambda
    using MediaCallback = std::function<void(
        const char* title,
        const char* artist,
        bool        isPlaying,
        uint8_t     volume     // 0~100，GMCS 不支持时为 0xFF
    )>;
    using StateCallback = std::function<void(State)>;

    // ── 公开 API ────────────────────────────────────────────
    NodeLib_GMCS();

    void begin(const char* deviceName = "NodeLib");
    void loop();

    void onMediaUpdate(MediaCallback cb);
    void onStateChange(StateCallback cb);

    State getState() const;
    void  restart();

    // 媒体控制（向 Android 发送命令）
    void cmdPlayPause();
    void cmdNext();
    void cmdPrev();

    // 多库共存：检查是否已初始化（可多次 begin 但只生效一次）
    static bool isInitialized();
    static void reset();

private:
    static State _state;
    static MediaCallback _cbMedia;
    static StateCallback _cbState;

    static void _setState(State s);
    static void _onConnect();
    static void _onDisconnect();
    static void _onSecurityDone(bool success);
    static void _discoverServices();

    struct Impl;
    static Impl* _impl;
};

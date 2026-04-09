#define NODELIB_DEBUG_LEVEL 2

#include <NodeLib_GMCS.h>

NodeLib_GMCS gmcs;

void onStateChange(NodeLib_GMCS::State s) {
    Serial.print("\n>>> GMCS State Changed: ");
    switch (s) {
        case NodeLib_GMCS::State::Idle:        Serial.println("Idle"); break;
        case NodeLib_GMCS::State::Advertising: Serial.println("Advertising"); break;
        case NodeLib_GMCS::State::Connecting:  Serial.println("Connecting"); break;
        case NodeLib_GMCS::State::Securing:    Serial.println("Securing"); break;
        case NodeLib_GMCS::State::Discovering: Serial.println("Discovering"); break;
        case NodeLib_GMCS::State::Running:     Serial.println("Running"); break;
        case NodeLib_GMCS::State::Error:       Serial.println("Error"); break;
    }
}

void onMediaUpdate(const char* title, const char* artist, bool isPlaying, uint8_t volume) {
    Serial.println("\n--- Media UPDATE ---");
    Serial.printf("Title: %s\n", title);
    Serial.printf("Artist: %s\n", artist);
    Serial.printf("State: %s\n", isPlaying ? "PLAYING" : "PAUSED");
    Serial.printf("Volume: %d\n", volume);
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n[*] ESP32 Android GMCS Test");
    gmcs.onStateChange(onStateChange);
    gmcs.onMediaUpdate(onMediaUpdate);
    
    // 确保你的 Android 手机在蓝牙菜单中搜索并点击配对
    gmcs.begin("ESP-GMCS");
}

void loop() {
    gmcs.loop();
    
    // 如果想要测试通过串口输入字符来控制 Android 的话：
    if (Serial.available()) {
        char ch = Serial.read();
        if (ch == 'p') {
            gmcs.cmdPlayPause();
            Serial.println("Send: Play/Pause toggled");
        } else if (ch == 'n') {
            gmcs.cmdNext();
            Serial.println("Send: Next");
        } else if (ch == 'b') {
            gmcs.cmdPrev();
            Serial.println("Send: Previous");
        }
    }
}

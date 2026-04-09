/**
 * NodeLib_GMCS — 实现
 * ASTROLAB / node0
 *
 * BLE 连接流程：
 *   Advertising
 *   → Android 连接 → 配对/加密
 *   → 发现 GMCS 服务 (1849)
 *   → 订阅 characteristics (Title, Player Name, State)
 *   → Running（持续接收媒体信息）
 *
 * 与 NodeLib_ANCS 共存：支持同一 ESP32 同时连接 iOS 和 Android
 */

#include "NodeLib_GMCS.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEClient.h>
#include <BLEUtils.h>

#if NODELIB_DEBUG_LEVEL >= 2
  #define NL_LOGI(fmt, ...) Serial.printf("[GMCS] " fmt "\n", ##__VA_ARGS__)
#else
  #define NL_LOGI(...) do {} while(0)
#endif
#if NODELIB_DEBUG_LEVEL >= 1
  #define NL_LOGE(fmt, ...) Serial.printf("[GMCS][E] " fmt "\n", ##__VA_ARGS__)
#else
  #define NL_LOGE(...) do {} while(0)
#endif

// GMCS UUIDs
static const char* UUID_SVC_GMCS = "1849";
static const char* UUID_CHR_PLAYER_NAME = "2B93";
static const char* UUID_CHR_TRACK_TITLE = "2B97";
static const char* UUID_CHR_MEDIA_STATE = "2BA3";
static const char* UUID_CHR_CONTROL_PT  = "2BA4";

// GMCS Opcodes
#define GMCS_OP_PLAY 0x01
#define GMCS_OP_PAUSE 0x02
#define GMCS_OP_PREV 0x30
#define GMCS_OP_NEXT 0x31

// 静态成员（支持多实例共存）
NodeLib_GMCS::State NodeLib_GMCS::_state = NodeLib_GMCS::State::Idle;
NodeLib_GMCS::MediaCallback NodeLib_GMCS::_cbMedia;
NodeLib_GMCS::StateCallback NodeLib_GMCS::_cbState;
NodeLib_GMCS::Impl* NodeLib_GMCS::_impl = nullptr;

class GmcsServerCB : public BLEServerCallbacks {
    void onConnect(BLEServer* s, esp_ble_gatts_cb_param_t* p) override {
        if (!s_instance) return;
        NL_LOGI("Android connected");
        s_instance->_impl->remoteAddr = new BLEAddress(p->connect.remote_bda);
        s_instance->_onConnect();
    }
    void onDisconnect(BLEServer* s) override {
        if (!s_instance) return;
        NL_LOGI("Android disconnected");
        s_instance->_onDisconnect();
    }
};

class GmcsSecurityCB : public BLESecurityCallbacks {
    uint32_t onPassKeyRequest() override { return 0; }
    void onPassKeyNotify(uint32_t passKey) override {}
    bool onConfirmPIN(uint32_t pin) override { return true; }
    bool onSecurityRequest() override { return true; }
    void onAuthenticationComplete(esp_ble_auth_cmpl_t result) override {
        if (!s_instance) return;
        bool ok = (result.success == true);
        NL_LOGI("Auth %s", ok ? "OK" : "FAIL");
        s_instance->_onSecurityDone(ok);
    }
};

static NodeLib_GMCS* s_instance = nullptr;

static void onGmcsNotify(BLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool) {
    if (!s_instance || len == 0) return;
    NodeLib_GMCS::Impl* im = s_instance->_impl;
    bool changed = false;
    std::string uuidObj = chr->getUUID().toString();

    if (uuidObj == BLEUUID(UUID_CHR_TRACK_TITLE).toString()) {
        uint16_t vlen = min((uint16_t)len, (uint16_t)(sizeof(im->mediaTitle) - 1));
        memcpy(im->mediaTitle, data, vlen);
        im->mediaTitle[vlen] = '\0';
        changed = true;
        NL_LOGI("Title changed: %s", im->mediaTitle);
    }
    else if (uuidObj == BLEUUID(UUID_CHR_PLAYER_NAME).toString()) {
        uint16_t vlen = min((uint16_t)len, (uint16_t)(sizeof(im->mediaArtist) - 1));
        memcpy(im->mediaArtist, data, vlen);
        im->mediaArtist[vlen] = '\0';
        changed = true;
        NL_LOGI("Player Name (Artist): %s", im->mediaArtist);
    }
    else if (uuidObj == BLEUUID(UUID_CHR_MEDIA_STATE).toString()) {
        im->mediaPlaying = (data[0] == 0x01); // 0x01 = playing
        changed = true;
        NL_LOGI("State changed: %s", im->mediaPlaying ? "Playing" : "Stopped/Paused");
    }

    if (changed && s_instance->_cbMedia) {
        s_instance->_cbMedia(im->mediaTitle, im->mediaArtist, im->mediaPlaying, im->mediaVolume);
    }
}

NodeLib_GMCS::NodeLib_GMCS() {
    // 不创建新实例，使用全局静态变量
}

static bool s_isInitialized = false;

bool NodeLib_GMCS::isInitialized() {
    return s_isInitialized;
}

void NodeLib_GMCS::reset() {
    s_isInitialized = false;
    s_instance = nullptr;
    _impl = nullptr;
}

void NodeLib_GMCS::begin(const char* deviceName) {
    if (s_isInitialized) {
        NL_LOGI("NodeLib_GMCS already initialized");
        return;
    }
    s_isInitialized = true;
    s_instance = this;
    _setState(State::Advertising);

    BLEDevice::init(deviceName);
    BLEDevice::setEncryptionLevel(ESP_BLE_SEC_ENCRYPT);

    // 与 NodeLib_ANCS 保持一致：static 栈对象，不用堆分配
    static GmcsSecurityCB secCb;
    static GmcsServerCB   srvCb;
    static BLESecurity    sec;
    sec.setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
    sec.setCapability(ESP_IO_CAP_NONE);
    sec.setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    BLEDevice::setSecurityCallbacks(&secCb);

    _impl = new NodeLib_GMCS::Impl();
    _impl->server = BLEDevice::createServer();
    _impl->server->setCallbacks(&srvCb);

    BLEAdvertising* adv = BLEDevice::getAdvertising();
    adv->addServiceUUID(UUID_SVC_GMCS);
    adv->setScanResponse(true);
    adv->setMinPreferred(0x06);
    BLEDevice::startAdvertising();

    NL_LOGI("Advertising GMCS as '%s'", deviceName);
}

static constexpr uint32_t GMCS_DISCOVER_TIMEOUT_MS = 10000;

void NodeLib_GMCS::loop() {
    if (_state == State::Discovering && _impl && _impl->discoverStartMs > 0) {
        if (millis() - _impl->discoverStartMs > GMCS_DISCOVER_TIMEOUT_MS) {
            NL_LOGE("Discovery timeout, reconnecting");
            _impl->discoverStartMs = 0;
            _onDisconnect();
        }
    }
}

void NodeLib_GMCS::onMediaUpdate(MediaCallback cb) {
    if (_cbMedia) _cbMedia = cb;
    else _cbMedia = cb;
}

void NodeLib_GMCS::onStateChange(StateCallback cb) { _cbState = cb; }
NodeLib_GMCS::State NodeLib_GMCS::getState() const { return _state; }

void NodeLib_GMCS::restart() { _onDisconnect(); }

void NodeLib_GMCS::_setState(State s) {
    if (_state == s) return;
    _state = s;
    if (_cbState) _cbState(s);
    NL_LOGI("State -> %d", (int)s);
}

void NodeLib_GMCS::_onConnect() {
    _setState(State::Connecting);
    _setState(State::Securing);
}

void NodeLib_GMCS::_onDisconnect() {
    _setState(State::Advertising);
    if (_impl) {
        _impl->pairingDone = false;
        _impl->gmcsFound = false;
        _impl->chrPlayerName = nullptr;
        _impl->chrTrackTitle = nullptr;
        _impl->chrMediaState = nullptr;
        _impl->chrControlPt = nullptr;
        if (_impl->client) {
            _impl->client->disconnect();
            delete _impl->client;
            _impl->client = nullptr;
        }
        if (_impl->remoteAddr) {
            delete _impl->remoteAddr;
            _impl->remoteAddr = nullptr;
        }
    }
    BLEDevice::startAdvertising();
}

void NodeLib_GMCS::_onSecurityDone(bool success) {
    if (!success) {
        NL_LOGE("Pairing failed");
        _setState(State::Error);
        _onDisconnect();
        return;
    }
    if (_impl) _impl->pairingDone = true;
    _discoverServices();
}

void NodeLib_GMCS::_discoverServices() {
    _setState(State::Discovering);
    if (_impl) _impl->discoverStartMs = millis();
    if (!_impl || !_impl->remoteAddr) { _onDisconnect(); return; }

    _impl->client = BLEDevice::createClient();
    if (!_impl->client->connect(*_impl->remoteAddr)) {
        NL_LOGE("Client connect failed");
        _onDisconnect();
        return;
    }
    NL_LOGI("Client connected, searching GMCS (1849)...");

    BLERemoteService* svc = _impl->client->getService(UUID_SVC_GMCS);
    if (!svc) {
        NL_LOGE("GMCS Service not found. Check Android Media Privileges.");
        _onDisconnect();
        return;
    }

    _impl->chrPlayerName = svc->getCharacteristic(UUID_CHR_PLAYER_NAME);
    _impl->chrTrackTitle = svc->getCharacteristic(UUID_CHR_TRACK_TITLE);
    _impl->chrMediaState = svc->getCharacteristic(UUID_CHR_MEDIA_STATE);
    _impl->chrControlPt = svc->getCharacteristic(UUID_CHR_CONTROL_PT);

    if (_impl->chrPlayerName && _impl->chrPlayerName->canNotify()) {
        _impl->chrPlayerName->registerForNotify(onGmcsNotify);
    }
    if (_impl->chrTrackTitle && _impl->chrTrackTitle->canNotify()) {
        _impl->chrTrackTitle->registerForNotify(onGmcsNotify);
    }
    if (_impl->chrMediaState && _impl->chrMediaState->canNotify()) {
        _impl->chrMediaState->registerForNotify(onGmcsNotify);
    }

    _impl->gmcsFound = true;
    _setState(State::Running);
    NL_LOGI("Running (GMCS Configured)");

    if (_impl->chrMediaState && _impl->chrMediaState->canRead()) {
        std::string val = _impl->chrMediaState->readValue();
        if (val.length() > 0) {
            _impl->mediaPlaying = (val[0] == 0x01);
            if (s_instance && s_instance->_cbMedia) {
                s_instance->_cbMedia(
                    _impl->mediaTitle, _impl->mediaArtist,
                    _impl->mediaPlaying, _impl->mediaVolume
                );
            }
        }
    }
}

struct NodeLib_GMCS::Impl {
    BLEServer* server = nullptr;
    BLEClient* client = nullptr;
    BLEAddress* remoteAddr = nullptr;

    BLERemoteCharacteristic* chrPlayerName = nullptr;
    BLERemoteCharacteristic* chrTrackTitle = nullptr;
    BLERemoteCharacteristic* chrMediaState = nullptr;
    BLERemoteCharacteristic* chrControlPt = nullptr;

    bool pairingDone = false;
    bool gmcsFound = false;
    uint32_t discoverStartMs = 0;

    char mediaTitle[128] = {0};
    char mediaArtist[128] = {0};
    bool mediaPlaying = false;
    uint8_t mediaVolume = 0xFF;
};

void NodeLib_GMCS::cmdPlayPause() {
    if (!_impl->chrControlPt || !_impl->gmcsFound) return;
    uint8_t op = _impl->mediaPlaying ? GMCS_OP_PAUSE : GMCS_OP_PLAY;
    _impl->chrControlPt->writeValue(&op, 1, true);
    NL_LOGI("Sent %s", op == GMCS_OP_PLAY ? "PLAY" : "PAUSE");
}
void NodeLib_GMCS::cmdNext() {
    if (!_impl->chrControlPt || !_impl->gmcsFound) return;
    uint8_t op = GMCS_OP_NEXT;
    _impl->chrControlPt->writeValue(&op, 1, true);
    NL_LOGI("Sent NEXT");
}
void NodeLib_GMCS::cmdPrev() {
    if (!_impl->chrControlPt || !_impl->gmcsFound) return;
    uint8_t op = GMCS_OP_PREV;
    _impl->chrControlPt->writeValue(&op, 1, true);
    NL_LOGI("Sent PREV");
}

void NodeLib_GMCS::_setState(State s) {
    if (_state == s) return;
    _state = s;
    if (_cbState) _cbState(s);
    NL_LOGI("State -> %d", (int)s);
}

void NodeLib_GMCS::_onConnect() {
    _setState(State::Connecting);
    _setState(State::Securing);
}

void NodeLib_GMCS::_onDisconnect() {
    _setState(State::Advertising);
    _impl->pairingDone = false;
    _impl->gmcsFound   = false;
    _impl->chrPlayerName = nullptr;
    _impl->chrTrackTitle = nullptr;
    _impl->chrMediaState = nullptr;
    _impl->chrControlPt  = nullptr;
    
    if (_impl->client) {
        _impl->client->disconnect();
        delete _impl->client;
        _impl->client = nullptr;
    }
    if (_impl->remoteAddr) {
        delete _impl->remoteAddr;
        _impl->remoteAddr = nullptr;
    }
    BLEDevice::startAdvertising();
}

void NodeLib_GMCS::_onSecurityDone(bool success) {
    if (!success) {
        NL_LOGE("Pairing failed");
        _setState(State::Error);
        _onDisconnect();
        return;
    }
    _impl->pairingDone = true;
    _discoverServices();
}

void NodeLib_GMCS::_discoverServices() {
    _setState(State::Discovering);
    _impl->discoverStartMs = millis();
    if (!_impl->remoteAddr) { _onDisconnect(); return; }

    _impl->client = BLEDevice::createClient();
    if (!_impl->client->connect(*_impl->remoteAddr)) {
        NL_LOGE("Client connect failed");
        _onDisconnect();
        return;
    }
    NL_LOGI("Client connected, searching GMCS (1849)...");

    BLERemoteService* svc = _impl->client->getService(UUID_SVC_GMCS);
    if (!svc) {
        NL_LOGE("GMCS Service not found. Check Android Media Privileges.");
        _onDisconnect();
        return;
    }

    _impl->chrPlayerName = svc->getCharacteristic(UUID_CHR_PLAYER_NAME);
    _impl->chrTrackTitle = svc->getCharacteristic(UUID_CHR_TRACK_TITLE);
    _impl->chrMediaState = svc->getCharacteristic(UUID_CHR_MEDIA_STATE);
    _impl->chrControlPt  = svc->getCharacteristic(UUID_CHR_CONTROL_PT);

    if (_impl->chrPlayerName && _impl->chrPlayerName->canNotify()) {
        _impl->chrPlayerName->registerForNotify(onGmcsNotify);
    }
    if (_impl->chrTrackTitle && _impl->chrTrackTitle->canNotify()) {
        _impl->chrTrackTitle->registerForNotify(onGmcsNotify);
    }
    if (_impl->chrMediaState && _impl->chrMediaState->canNotify()) {
        _impl->chrMediaState->registerForNotify(onGmcsNotify);
    }

    _impl->gmcsFound = true;
    _setState(State::Running);
    NL_LOGI("Running (GMCS Configured)");

    if (_impl->chrMediaState && _impl->chrMediaState->canRead()) {
        std::string val = _impl->chrMediaState->readValue();
        if (val.length() > 0) {
            _impl->mediaPlaying = (val[0] == 0x01);
            if (s_instance->_cbMedia) {
                s_instance->_cbMedia(
                    _impl->mediaTitle, _impl->mediaArtist, 
                    _impl->mediaPlaying, _impl->mediaVolume
                );
            }
        }
    }
}

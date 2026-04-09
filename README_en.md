# NodeLib_GMCS

ASTROLAB / node0 — Android Media Control Service Library (UNTESTED)

> [English](README_en.md) | [中文](README.md)

> UNTESTED - Currently a conceptual implementation. Recommended for development reference only, not for production use.

---

## Overview

NodeLib_GMCS provides Generic Media Control Service (GMCS) support for ESP32, adapted for Android Automotive and Android 13+ in-car scenarios.

### Supported Features

- Media playback status monitoring (play/pause)
- Track/artist information retrieval
- Cross-device media control (play/pause/next/prev)
- Media state subscription and updates
- Error handling and connection state management

### Protocol Details

GMCS is based on Android in-car media control service, using the following service UUIDs:

| UUID | Name | Description |
|------|------|--------------|
| `0x1849` | Service GMCS | GMCS Service |
| `0x2BA3` | Media State | Playback Status (play/pause) |
| `0x2BA4` | Control Point | Control Point (play/pause/next/prev) |
| `0x2B93` | Player Name | Player Name |
| `0x2B97` | Current Track | Current Track |

---

## Quick Start

### Installation

```bash
# Arduino IDE
# Tools → Library Manager → Install "ESP32 by Espressif"
# Tools → Library Manager → Install "BluetoothFy BLE"
```

### Basic Usage

```cpp
#include "NodeLib_GMCS.h"

NodeLib_GMCS gmcs;

void setup() {
  Serial.begin(115200);
  gmcs.begin("NodeLib_GMCS");

  // Listen for media updates
  gmcs.onMediaUpdate([](const char* title, const char* artist, bool isPlaying, uint8_t volume) {
    Serial.printf("Title: %s, Artist: %s, Playing: %s, Volume: %d%%\n",
      title ? title : "", artist ? artist : "", isPlaying ? "YES" : "NO", volume);
  });

  // State change callback
  gmcs.onStateChange([](NodeLib_GMCS::State s) {
    Serial.printf("State: %d\n", (int)s);
  });
}

void loop() {
  gmcs.loop();

  // Control playback
  // gmcs.cmdPlayPause();
  // gmcs.cmdNext();
  // gmcs.cmdPrev();

  delay(1);
}
```

---

## API Reference

### Lifecycle

| Method | Description |
|--------|-------------|
| `begin(const char* name)` | Initialize and start broadcasting |
| `loop()` | Process BLE events (must be called in `loop()`) |
| `restart()` | Re-initialize |
| `isConnected()` | Check connection status |

### Media Control

| Method | Description |
|--------|-------------|
| `cmdPlayPause()` | Toggle play/pause |
| `cmdNext()` | Next track |
| `cmdPrev()` | Previous track |

### Event Callbacks

```cpp
// Media update callback
void onMediaUpdate(
    const char* title,
    const char* artist,
    bool        isPlaying,
    uint8_t     volume
);

// State change callback
void onStateChange(State s);
```

---

## Status States

| State | Description |
|-------|----|
| `Idle` | Not initialized |
| `Advertising` | Broadcasting, waiting for Android connection |
| `Connecting` | Android connected, pairing in progress |
| `Securing` | Encryption pairing in progress |
| `Discovering` | GMCS service discovery |
| `Running` | GMCS ready, can control media |
| `Error` | Error or timeout |

---

## Architecture

```
NodeLib_GMCS/
  src/
    NodeLib_GMCS.h
    NodeLib_GMCS.cpp
  library.json
  README.md
  README_en.md
  examples/
    BriefCase/
      BriefCase.ino
    DualSystem/
      DualSystem.ino
```

---

## Compatibility

- ESP32
- Android 13+
- Android Automotive
- iOS dual-system coexistence (shared ESP32 with NodeLib_ANCS)

---

## Warnings

- **UNTESTED**: Currently a conceptual implementation, recommended for development reference only
- **Compatibility**: Only supports Android 13+ GMCS protocol
- **Security**: Requires Android BLE access enabled
- **Production**: Not recommended for production use, intended for prototype development only

---

## Contributing

Welcome to submit issues and PRs.

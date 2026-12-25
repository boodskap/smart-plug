// Stands in for the shared sensor_node.h: settings, one file, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);
void beforeRestart();

enum Link : uint8_t { kHomeReceiver = 0, kLorawan = 1 };
struct Settings {
  uint8_t link;
  sensorlink::Items<sensorlink::kMaxSettings> product;
};
extern Settings settings, flash;  // in use, and what a restart would find
extern bool describeNext;
extern uint16_t silentUplinks;
constexpr uint16_t LINK_CHECK_EVERY = 24;
struct FakeLorawan { bool joined; bool isActivated() { return joined; } };
extern FakeLorawan lorawan;
extern uint64_t fakeFile;  // 0: not there
inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
inline bool saveSettings(const Settings& s) { flash = s; return true; }
inline bool readFile(const char*, void* data, size_t size) { memcpy(data, &fakeFile, size); return fakeFile > 0; }
inline bool writeFile(const char*, const void* data, size_t size) { memcpy(&fakeFile, data, size); return true; }
void beginNode();
inline void runNode() {}

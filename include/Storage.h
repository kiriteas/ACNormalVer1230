#pragma once

#include <Arduino.h>

namespace Storage {

// WiFi 凭证
void saveWiFiCredentials(const String& ssid, const String& password);
bool loadWiFiCredentials(String& ssid, String& password);

// 阀门状态
void saveValveState(bool state);
bool loadValveState(bool& state);

// OTA 状态
void markOtaFailed(bool failed);
bool lastOtaFailed();

}  // namespace Storage

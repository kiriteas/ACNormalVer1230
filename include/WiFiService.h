#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <functional>

#include "LEDController.h"
#include "TimeService.h"

enum WiFiStatus {
  WIFI_DISCONNECTED,
  WIFI_CONNECTING,
  WIFI_CONNECTED
};

class WiFiService {
public:
  void begin(LEDController* led, TimeService* timeSvc, const std::function<void()>& onConnectedCb);
  void loop();
  void enterAPMode();
  void applyConfig(const String& ssid, const String& password);
  void forceReconnect();
  bool connected() const;
  WiFiStatus status() const;
  void scanAndReport(const std::function<void(const String&)>& sendFn);

private:
  void connect(const String& ssid, const String& password);
  void updateLED();
  unsigned long calculateBackoffDelay(int attempts) const;

  LEDController* ledController = nullptr;
  TimeService* timeService = nullptr;
  WiFiManager wm;
  WiFiStatus currentStatus = WIFI_DISCONNECTED;
  unsigned long lastConnectAttempt = 0;
  unsigned long connectionStartTime = 0;
  int reconnectAttempts = 0;
  std::function<void()> onConnected;
};

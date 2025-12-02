#include "WiFiService.h"

#include <esp_wifi.h>

#include "AppConfig.h"
#include "Storage.h"

void WiFiService::begin(LEDController* led, TimeService* timeSvc, const std::function<void()>& onConnectedCb) {
  ledController = led;
  timeService = timeSvc;
  onConnected = onConnectedCb;

  wm.setConfigPortalTimeout(240);
  wm.setWiFiAutoReconnect(false);

  WiFi.mode(WIFI_STA);
  esp_wifi_set_max_tx_power(20);

  lastConnectAttempt = millis();
  connect(DEFAULT_STASSID, DEFAULT_STAPSW);
}

void WiFiService::connect(const String& ssid, const String& password) {
  if (currentStatus == WIFI_CONNECTING) return;

  WiFi.disconnect();
  WiFi.begin(ssid.c_str(), password.c_str());

  currentStatus = WIFI_CONNECTING;
  connectionStartTime = millis();
  reconnectAttempts++;
  updateLED();

  Serial.printf("连接WiFi: %s (尝试 %d)\n", ssid.c_str(), reconnectAttempts);
}

void WiFiService::loop() {
  switch (currentStatus) {
    case WIFI_DISCONNECTED:
      if (millis() - lastConnectAttempt >= calculateBackoffDelay(reconnectAttempts)) {
        connect(DEFAULT_STASSID, DEFAULT_STAPSW);
        lastConnectAttempt = millis();
      }
      break;

    case WIFI_CONNECTING:
      if (WiFi.status() == WL_CONNECTED) {
        currentStatus = WIFI_CONNECTED;
        reconnectAttempts = 0;
        Serial.println("WiFi连接成功");
        Serial.print("IP地址: ");
        Serial.println(WiFi.localIP());
        if (timeService) {
          timeService->begin(get_url);
        }
        if (onConnected) onConnected();
      } else if (millis() - connectionStartTime > 10000) {
        currentStatus = WIFI_DISCONNECTED;
        if (reconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
          Serial.println("WiFi连接失败，重启设备");
          ESP.restart();
        }
      }
      break;

    case WIFI_CONNECTED:
      if (WiFi.status() != WL_CONNECTED) {
        currentStatus = WIFI_DISCONNECTED;
        Serial.println("WiFi连接已断开");
      }
      break;
  }

  updateLED();
}

void WiFiService::enterAPMode() {
  Serial.println("进入AP模式配置WiFi...");

  WiFi.disconnect();
  delay(100);
  wm.resetSettings();

  String macAddress = WiFi.macAddress();
  String apNameStr = "ESP32_Valve_AP_" + macAddress.substring(macAddress.length() - 8);

  bool res = wm.startConfigPortal(apNameStr.c_str());
  if (!res) {
    Serial.println("AP 配置超时，重启设备");
    delay(3000);
    ESP.restart();
    return;
  }

  DEFAULT_STASSID = wm.getWiFiSSID();
  DEFAULT_STAPSW = wm.getWiFiPass();
  Storage::saveWiFiCredentials(DEFAULT_STASSID, DEFAULT_STAPSW);

  WiFi.softAPdisconnect(true);
  WiFi.disconnect();
  delay(100);

  reconnectAttempts = 0;
  currentStatus = WIFI_DISCONNECTED;
  lastConnectAttempt = millis();
}

void WiFiService::applyConfig(const String& ssid, const String& password) {
  DEFAULT_STASSID = ssid;
  DEFAULT_STAPSW = password;
  Storage::saveWiFiCredentials(DEFAULT_STASSID, DEFAULT_STAPSW);
  forceReconnect();
}

void WiFiService::forceReconnect() {
  WiFi.disconnect();
  reconnectAttempts = 0;
  currentStatus = WIFI_DISCONNECTED;
  lastConnectAttempt = millis();
}

bool WiFiService::connected() const {
  return currentStatus == WIFI_CONNECTED;
}

WiFiStatus WiFiService::status() const {
  return currentStatus;
}

void WiFiService::scanAndReport(const std::function<void(const String&)>& sendFn) {
  int n = WiFi.scanNetworks();
  if (n <= 0) {
    if (sendFn) sendFn("没有找到任何网络");
    return;
  }

  for (int i = 0; i < n; ++i) {
    String ssid = WiFi.SSID(i);
    int rssi = WiFi.RSSI(i);
    String message = "SSID: " + ssid + ", RSSI: " + String(rssi) + " dBm";
    if (sendFn) sendFn(message);
    delay(100);
  }
}

void WiFiService::updateLED() {
  if (ledController == nullptr) return;

  switch (currentStatus) {
    case WIFI_DISCONNECTED:
      ledController->setState(1);
      break;
    case WIFI_CONNECTING:
      ledController->setState(2);
      break;
    case WIFI_CONNECTED:
      ledController->setState(3);
      break;
  }
}

unsigned long WiFiService::calculateBackoffDelay(int attempts) const {
  const unsigned long baseInterval = 5000;
  return min(baseInterval * (1UL << attempts), baseInterval * 64) + random(0, 500);
}

#include "TimeService.h"

#include <HTTPClient.h>

void TimeService::begin(const String& url) {
  timeUrl = url;
  syncFromNetwork();
}

bool TimeService::syncFromNetwork() {
  if (timeUrl.isEmpty()) return false;

  HTTPClient http;
  http.begin(timeUrl);
  int httpResponseCode = http.GET();

  if (httpResponseCode == 200) {
    String response = http.getString();
    sscanf(response.c_str(), "%d:%d:%d", &hour_, &minute_, &second_);

    networkSyncTime = millis();
    lastNetworkSyncMillis = networkSyncTime;
    isSynced = true;
    http.end();
    return true;
  }

  http.end();
  return false;
}

void TimeService::update() {
  unsigned long currentMillis = millis();

  if (!isSynced) return;

  if (currentMillis - lastLocalUpdateMillis >= LOCAL_UPDATE_INTERVAL) {
    lastLocalUpdateMillis = currentMillis;
    unsigned long elapsedSeconds = (currentMillis - networkSyncTime) / 1000;
    int totalSeconds = (hour_ * 3600 + minute_ * 60 + second_ + elapsedSeconds) % 86400;
    hour_ = totalSeconds / 3600;
    minute_ = (totalSeconds % 3600) / 60;
    second_ = totalSeconds % 60;
  }

  if (currentMillis - lastNetworkSyncMillis >= NETWORK_SYNC_INTERVAL) {
    syncFromNetwork();
  }
}

String TimeService::formatted() const {
  char buffer[10];
  snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", hour_, minute_, second_);
  return String(buffer);
}

int TimeService::hour() const {
  return hour_;
}

int TimeService::minute() const {
  return minute_;
}

int TimeService::second() const {
  return second_;
}

bool TimeService::synced() const {
  return isSynced;
}

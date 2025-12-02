#pragma once

#include <Arduino.h>

class TimeService {
public:
  void begin(const String& url);
  void update();
  String formatted() const;
  int hour() const;
  int minute() const;
  int second() const;
  bool synced() const;

private:
  bool syncFromNetwork();

  int hour_ = 0;
  int minute_ = 0;
  int second_ = 0;

  String timeUrl;
  unsigned long lastNetworkSyncMillis = 0;
  unsigned long lastLocalUpdateMillis = 0;
  unsigned long networkSyncTime = 0;
  bool isSynced = false;

  static constexpr unsigned long NETWORK_SYNC_INTERVAL = 60 * 1000;
  static constexpr unsigned long LOCAL_UPDATE_INTERVAL = 1000;
};

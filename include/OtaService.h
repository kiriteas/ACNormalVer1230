#pragma once

#include <Arduino.h>
#include <functional>

class OtaService {
public:
  void begin();
  void updateFirmware(const String& url, const std::function<void(const String&)>& notify);

private:
  void logPartitions();
};

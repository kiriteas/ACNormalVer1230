#pragma once

#include <Arduino.h>

class LEDController {
public:
  void begin(uint8_t pin);
  void setState(uint8_t state);
  void loop();

private:
  uint8_t ledPin = 0;
  uint8_t state = 1;  // 1=0.5s闪，2=常亮，3=慢闪
  bool ledOn = false;
  unsigned long prevMillis = 0;
};

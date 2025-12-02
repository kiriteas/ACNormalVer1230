#pragma once

#include <Arduino.h>
#include <OneButton.h>

class ButtonService {
public:
  void begin(uint8_t pin,
             callbackFunction singleClick,
             callbackFunction doubleClick,
             callbackFunction longPress);
  void loop();

private:
  OneButton button{0, false};
};

#include "ButtonService.h"

void ButtonService::begin(uint8_t pin,
                          callbackFunction singleClick,
                          callbackFunction doubleClick,
                          callbackFunction longPress) {
  button = OneButton(pin, false);
  button.attachClick(singleClick);
  button.attachDoubleClick(doubleClick);
  button.attachLongPressStart(longPress);
  button.setPressMs(5000);  // 长按 5s
}

void ButtonService::loop() {
  button.tick();
}

#include "LEDController.h"

void LEDController::begin(uint8_t pin) {
  ledPin = pin;
  pinMode(ledPin, OUTPUT);
}

void LEDController::setState(uint8_t newState) {
  state = newState;
}

void LEDController::loop() {
  unsigned long currentMillis = millis();

  switch (state) {
    case 1:  // 0.5s亮，0.5s灭
      if (currentMillis - prevMillis >= 500) {
        prevMillis = currentMillis;
        ledOn = !ledOn;
        digitalWrite(ledPin, ledOn ? HIGH : LOW);
      }
      break;

    case 2:  // 常亮
      digitalWrite(ledPin, HIGH);
      ledOn = true;
      break;

    case 3:  // 1s周期，亮0.2s
      if (ledOn) {
        if (currentMillis - prevMillis >= 200) {
          prevMillis = currentMillis;
          ledOn = false;
          digitalWrite(ledPin, LOW);
        }
      } else {
        if (currentMillis - prevMillis >= 800) {
          prevMillis = currentMillis;
          ledOn = true;
          digitalWrite(ledPin, HIGH);
        }
      }
      break;

    default:
      digitalWrite(ledPin, LOW);
      ledOn = false;
      break;
  }
}

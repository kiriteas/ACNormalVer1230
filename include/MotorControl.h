#pragma once

#include <Arduino.h>
#include <functional>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

enum class MotorCommand {
  TurnOn,
  TurnOff
};

using SendWithAck = std::function<void(const String& message, bool needAskAck)>;

class MotorController {
public:
  void begin(uint8_t pinForward, uint8_t pinReverse, SendWithAck sender);
  void request(MotorCommand cmd);
  void loop();
  bool valveState() const;

private:
  void initQueue();
  void startMotor(MotorCommand cmd);
  void checkRuntime();

  QueueHandle_t commandQueue = nullptr;
  uint8_t pinF = 0;
  uint8_t pinR = 0;
  bool valveOpened = false;
  bool motorRunning = false;
  unsigned long motorStartTime = 0;
  SendWithAck sendFn;
};

#include "MotorControl.h"

#include "AppConfig.h"
#include "Storage.h"

void MotorController::begin(uint8_t pinForward, uint8_t pinReverse, SendWithAck sender) {
  pinF = pinForward;
  pinR = pinReverse;
  sendFn = sender;

  pinMode(pinF, OUTPUT);
  pinMode(pinR, OUTPUT);
  digitalWrite(pinF, LOW);
  digitalWrite(pinR, LOW);

  bool savedState = false;
  Storage::loadValveState(savedState);
  valveOpened = savedState;

  initQueue();
}

void MotorController::initQueue() {
  if (commandQueue == nullptr) {
    commandQueue = xQueueCreate(5, sizeof(MotorCommand));
  }
}

void MotorController::request(MotorCommand cmd) {
  if (commandQueue != nullptr) {
    xQueueSend(commandQueue, &cmd, 0);
  }
}

void MotorController::startMotor(MotorCommand cmd) {
  if (motorRunning) {
    return;
  }

  if (cmd == MotorCommand::TurnOn) {
    digitalWrite(pinF, HIGH);
    digitalWrite(pinR, LOW);
    valveOpened = true;
  } else {
    digitalWrite(pinR, HIGH);
    digitalWrite(pinF, LOW);
    valveOpened = false;
  }

  motorStartTime = millis();
  motorRunning = true;
  Storage::saveValveState(valveOpened);
}

void MotorController::checkRuntime() {
  if (motorRunning && millis() - motorStartTime >= OPtime) {
    digitalWrite(pinF, LOW);
    digitalWrite(pinR, LOW);
    motorRunning = false;

    if (sendFn) {
      sendFn(valveOpened ? "阀门已开启" : "阀门已关闭", true);
    }

    Storage::saveValveState(valveOpened);
  }
}

void MotorController::loop() {
  MotorCommand cmd;
  if (commandQueue != nullptr && xQueueReceive(commandQueue, &cmd, 0) == pdTRUE) {
    startMotor(cmd);
  }
  checkRuntime();
}

bool MotorController::valveState() const {
  return valveOpened;
}

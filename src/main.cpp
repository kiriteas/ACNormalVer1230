#include <Arduino.h>
#include <WiFi.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "AppConfig.h"
#include "ButtonService.h"
#include "LEDController.h"
#include "MotorControl.h"
#include "OtaService.h"
#include "Storage.h"
#include "TcpService.h"
#include "TimeService.h"
#include "WiFiService.h"

// 全局服务实例
LEDController ledController;
TimeService timeService;
WiFiService wifiService;
TcpService tcpService;
MotorController motorController;
ButtonService buttonService;
OtaService otaService;

// 前置声明
void loadDeviceInfo();
void handleTimedTasks();

// FreeRTOS 任务
void WiFiTask(void* pvParameters) {
  for (;;) {
    wifiService.loop();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void TcpTask(void* pvParameters) {
  for (;;) {
    tcpService.loop();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void MotorTask(void* pvParameters) {
  for (;;) {
    motorController.loop();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void LedTask(void* pvParameters) {
  for (;;) {
    ledController.loop();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void TimeTask(void* pvParameters) {
  for (;;) {
    timeService.update();
    handleTimedTasks();
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void ButtonTask(void* pvParameters) {
  for (;;) {
    buttonService.loop();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void SerialTask(void* pvParameters) {
  for (;;) {
    tcpService.handleSerialInput();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void loadDeviceInfo() {
  WiFi.mode(WIFI_STA);
  String macStr = WiFi.macAddress();
  bool found = false;
  for (int i = 0; i < numDevices; i++) {
    if (deviceTable[i].macAddress.equals(macStr)) {
      TOPIC = deviceTable[i].TOPIC;
      upUrl = deviceTable[i].upUrl;
      Serial.printf("Device Info - TOPIC: %s\n", TOPIC.c_str());
      Serial.printf("upUrl: %s\n", upUrl.c_str());
      found = true;
      break;
    }
  }
  if (!found) {
    Serial.println("No device found with this MAC address.");
    TOPIC = "";
    upUrl = "";
  }
}

void handleTimedTasks() {
  if (!timeService.synced()) return;

  int currentHour = timeService.hour();
  int currentMinute = timeService.minute();
  int currentSecond = timeService.second();

  static bool midnightRestartDone = false;
  if (currentHour == 4 && currentMinute == 0 && currentSecond >= 0 && currentSecond < 5) {
    if (!midnightRestartDone) {
      vTaskDelay(pdMS_TO_TICKS(1000));
      ESP.restart();
      midnightRestartDone = true;
    }
  } else {
    midnightRestartDone = false;
  }

  if (currentHour > 11 && currentHour < 18) {
    MAX_RECONNECT_ATTEMPTS = 3;
    KEEPALIVEATIME = 20 * 1000;
  } else {
    MAX_RECONNECT_ATTEMPTS = 5;
    KEEPALIVEATIME = 50 * 1000;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  loadDeviceInfo();

  String savedSSID, savedPassword;
  if (Storage::loadWiFiCredentials(savedSSID, savedPassword)) {
    DEFAULT_STASSID = savedSSID;
    DEFAULT_STAPSW = savedPassword;
    Serial.println("已加载保存的WiFi信息");
  } else {
    Serial.println("未找到保存的WiFi信息，使用默认值");
  }

  ledController.begin(LED_PIN);

  motorController.begin(MotorF_AC, MotorR_AC, [](const String& msg, bool needAck) {
    tcpService.sendMessage(msg, needAck);
  });

  pinMode(BUTTON_PIN, INPUT_PULLDOWN);
  buttonService.begin(
      BUTTON_PIN,
      []() { motorController.request(MotorCommand::TurnOn); },
      []() { motorController.request(MotorCommand::TurnOff); },
      []() { wifiService.enterAPMode(); });

  otaService.begin();

  wifiService.begin(&ledController, &timeService, []() {
    Serial.println("WiFi 已连接，准备TCP服务");
  });

  tcpService.begin(&motorController, &wifiService, &otaService, &timeService);

  // 创建任务
  xTaskCreate(WiFiTask, "WiFiTask", 4096, nullptr, 1, nullptr);
  xTaskCreate(TcpTask, "TcpTask", 4096, nullptr, 1, nullptr);
  xTaskCreate(MotorTask, "MotorTask", 4096, nullptr, 1, nullptr);
  xTaskCreate(LedTask, "LedTask", 2048, nullptr, 1, nullptr);
  xTaskCreate(TimeTask, "TimeTask", 4096, nullptr, 1, nullptr);
  xTaskCreate(ButtonTask, "ButtonTask", 2048, nullptr, 1, nullptr);
  xTaskCreate(SerialTask, "SerialTask", 2048, nullptr, 1, nullptr);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}

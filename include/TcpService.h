#pragma once

#include <Arduino.h>
#include <WiFiClient.h>

#include "MotorControl.h"
#include "OtaService.h"
#include "TimeService.h"
#include "WiFiService.h"

class TcpService {
public:
  void begin(MotorController* motorCtrl, WiFiService* wifiSvc, OtaService* otaSvc, TimeService* timeSvc);
  void loop();
  void sendMessage(const String& message, bool needAskAck = false);
  void sendRaw(const String& payload);
  void handleSerialInput();

private:
  void startTCPClient();
  void checkConnection();
  void handleReceivedData();
  void processCommand(const String& cmd);
  bool checkAsk();
  void sendCheckWifiInfo();
  void applyConfig(const String& msg);

  WiFiClient tcpClient;
  MotorController* motor = nullptr;
  WiFiService* wifi = nullptr;
  OtaService* ota = nullptr;
  TimeService* timeService = nullptr;

  String tcpBuffer;
  unsigned int tcpBuffIndex = 0;
  unsigned long tcpPreTick = 0;
  unsigned long preHeartTick = 0;
  unsigned long preTCPStartTick = 0;
  bool preTCPConnected = false;

  bool waitingForASK = false;
  unsigned long askSendTime = 0;
  int askRetryCount = 0;
  String lastSentMessage;
};

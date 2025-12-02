#include "TcpService.h"

#include <WiFi.h>

#include "AppConfig.h"

void TcpService::begin(MotorController* motorCtrl, WiFiService* wifiSvc, OtaService* otaSvc, TimeService* timeSvc) {
  motor = motorCtrl;
  wifi = wifiSvc;
  ota = otaSvc;
  timeService = timeSvc;
}

void TcpService::startTCPClient() {
  if (TOPIC.isEmpty()) return;

  if (tcpClient.connect(TCP_SERVER_ADDR, atoi(TCP_SERVER_PORT))) {
    Serial.printf("Connected to server: %s:%d\r\n", TCP_SERVER_ADDR, atoi(TCP_SERVER_PORT));
    String tcpTemp = "cmd=1&uid=" + UID + "&topic=" + TOPIC + "\r\n";
    sendRaw(tcpTemp);
    preTCPConnected = true;
    tcpClient.setNoDelay(true);
  } else {
    Serial.printf("Failed to connect server: %s\r\n", TCP_SERVER_ADDR);
    tcpClient.stop();
    preTCPConnected = false;
  }
  preTCPStartTick = millis();
}

void TcpService::checkConnection() {
  if (!tcpClient.connected()) {
    if (preTCPConnected) {
      preTCPConnected = false;
      preTCPStartTick = millis();
      Serial.println("TCP Client disconnected.");
      tcpClient.stop();
    } else if (millis() - preTCPStartTick > 1000) {
      startTCPClient();
    }
  } else {
    if (millis() - preHeartTick >= KEEPALIVEATIME) {
      preHeartTick = millis();
      sendRaw("cmd=0&msg=keep\r\n");
    }
  }
}

void TcpService::sendRaw(const String& payload) {
  if (!tcpClient.connected()) {
    Serial.println("TCP 未连接，无法发送数据");
    return;
  }
  tcpClient.print(payload);
  Serial.println("发送消息：" + payload);
  preHeartTick = millis();
}

void TcpService::sendMessage(const String& message, bool needAskAck) {
  String upstr = "cmd=2&uid=" + UID + "&topic=" + TOPIC + "/set" + "&msg=" + message + "\r\n";
  lastSentMessage = upstr;
  sendRaw(upstr);

  if (needAskAck) {
    waitingForASK = true;
    askSendTime = millis();
    askRetryCount = 0;
  }
}

bool TcpService::checkAsk() {
  if (!waitingForASK) return true;

  if (millis() - askSendTime > 2000) {
    if (askRetryCount < MAX_ASK_RETRIES) {
      Serial.println("ASK 确认超时，准备重发");
      sendRaw(lastSentMessage);
      askSendTime = millis();
      askRetryCount++;
      return false;
    }
    Serial.println("ASK 确认失败，达到最大重试次数");
    waitingForASK = false;
    askRetryCount = 0;
    return false;
  }

  if (tcpBuffer.indexOf("cmd=2&res=1") != -1) {
    Serial.println("收到 ASK 确认");
    waitingForASK = false;
    askRetryCount = 0;
    tcpBuffer = "";
    return true;
  }

  return false;
}

void TcpService::applyConfig(const String& msg) {
  String copy = msg;
  copy.replace("\"", "");

  int index1 = copy.indexOf(' ');
  if (index1 == -1) return;

  String command = copy.substring(0, index1);
  if (command != "SET") return;

  int index2 = copy.indexOf(' ', index1 + 1);
  int index3 = copy.indexOf(' ', index2 + 1);
  if (index2 == -1 || index3 == -1) return;

  String configType = copy.substring(index1 + 1, index2);
  String ssid = copy.substring(index2 + 1, index3);
  String password = copy.substring(index3 + 1);

  if (configType == "WIFI" && wifi != nullptr) {
    Serial.printf("远程配置 WiFi SSID: %s\n", ssid.c_str());
    wifi->applyConfig(ssid, password);
  }
}

void TcpService::processCommand(const String& cmd) {
  if (cmd == "on") {
    if (motor) motor->request(MotorCommand::TurnOn);
    sendMessage("正在动作中", false);
  } else if (cmd == "off") {
    if (motor) motor->request(MotorCommand::TurnOff);
    sendMessage("正在动作中", false);
  } else if (cmd == "update") {
    sendMessage("<<<Updating>>>", false);
    if (ota) ota->updateFirmware(upUrl, [this](const String& msg) { sendMessage(msg); });
  } else if (cmd == "Version") {
    sendMessage(SoftVersion, false);
  } else if (cmd == "restart") {
    sendMessage("执行重启，倒计时5s", false);
    delay(5000);
    ESP.restart();
  } else if (cmd == "CheckWifi") {
    sendCheckWifiInfo();
  } else if (cmd == "RSSI") {
    if (wifi) wifi->scanAndReport([this](const String& msg) { sendMessage(msg, false); });
  } else if (cmd == "CheckState") {
    if (motor) {
      sendMessage(motor->valveState() ? "阀门已开启" : "阀门已关闭", false);
    }
  } else if (cmd == "PCB") {
    sendMessage(PCBVersion, false);
  } else {
    applyConfig(cmd);
  }
}

void TcpService::handleReceivedData() {
  while (tcpClient.available()) {
    char c = tcpClient.read();
    tcpBuffer += c;
    tcpBuffIndex++;
    tcpPreTick = millis();

    if (tcpBuffIndex >= 510) {
      tcpBuffIndex = 510;
      break;
    }
  }

  if ((tcpBuffer.length() >= 1) && (millis() - tcpPreTick >= 200)) {
    Serial.print("接收到信息: ");
    tcpBuffer.trim();
    Serial.println(tcpBuffer);

    if (tcpBuffer.indexOf("cmd=2&res=1") != -1) {
      waitingForASK = false;
      askRetryCount = 0;
    }

    String getMsg;
    if (tcpBuffer.length() > 15) {
      int topicIndex = tcpBuffer.indexOf("&topic=");
      if (topicIndex != -1) {
        topicIndex += 7;
        int msgIndex = tcpBuffer.indexOf("&msg=", topicIndex);
        if (msgIndex != -1) {
          getMsg = tcpBuffer.substring(msgIndex + 5);
        }
      }
    }

    getMsg.trim();
    if (!getMsg.isEmpty()) {
      processCommand(getMsg);
    }

    tcpBuffer = "";
    tcpBuffIndex = 0;
  }
}

void TcpService::sendCheckWifiInfo() {
  if (!wifi) return;

  String ssid = WiFi.SSID();
  IPAddress ip = WiFi.localIP();
  String mac = WiFi.macAddress();
  int rssi = WiFi.RSSI();
  sendMessage("Connected to=" + ssid, false);
  sendMessage("RSSI=" + String(rssi) + "dBm", false);
  sendMessage("IP=" + ip.toString(), false);
  sendMessage("MAC=" + mac, false);
}

void TcpService::loop() {
  if (wifi == nullptr || !wifi->connected()) {
    tcpClient.stop();
    preTCPConnected = false;
    return;
  }

  checkConnection();
  handleReceivedData();
  checkAsk();
}

void TcpService::handleSerialInput() {
  static String inputString;
  while (Serial.available()) {
    char inChar = Serial.read();
    if (inChar == '\n') {
      sendRaw(inputString + "\r\n");
      inputString = "";
    } else {
      inputString += inChar;
    }
  }
}

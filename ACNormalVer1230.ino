//IO定义： io10 按键， io4 LED ， IO 0 电机反转 ，IO1 电机正转
//////////////////////////////////////////////////////////此版代码为适配app测试板代码，上一版查看2.3.0txt
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <HTTPUpdate.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include "time.h"
#include <WiFiUdp.h>
#include <OneButton.h>

//ESP-IDF的OTA头文件
#include "esp_ota_ops.h"
#include "esp_image_format.h"

//巴法云服务器地址默认即可
#define TCP_SERVER_ADDR "bemfa.com"
//服务器端口，tcp创客云端口8344
#define TCP_SERVER_PORT "8344"

//********************需要修改的部分*******************//

String DEFAULT_STASSID = "You2";          // 默认WIFI名称
String DEFAULT_STAPSW = "wjzzjlhyxq704";  // 默认WIFI密码

const String SoftVersion = "2.3.0";                                   // 代码版本
const String PCBVersion = "阀门动作器控制板WIFI——Ver0.3-23.11.2024";  //PCB版本


const char* PREF_State = "ValveState";
Preferences preferences;

//于ASK确认机制
bool waitingForASK = false;
unsigned long askSendTime = 0;
int askRetryCount = 0;
const int MAX_ASK_RETRIES = 4;  //最大重发次数
String lastSentMessage = "";

///////////////设备mac与tpoic对应关系//设备表，新设备要添加对应的设备序列
String UID = "0ebfa814883b45ecb5fa43ac9289a4fa";  //注意核对用户私钥////
String TOPIC;
String upUrl;
String macAddress;

struct DeviceInfo {
  String macAddress;
  String TOPIC;
  String upUrl;
};

const DeviceInfo deviceTable[] = {
  //增加设备在此添加mac与topic对应序列
  { "98:3D:AE:A9:2E:00", "apptest001", "http://bin.bemfa.com/b/3BcMGViZmE4MTQ4ODNiNDVlY2I1ZmE0M2FjOTI4OWE0ZmE=apptest001.bin" },//c3 ,不同账号id
  { "F0:F5:BD:EA:0F:E8", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin" },  //测试用c3
  { "D8:3B:DA:E6:C3:BC", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin" },                                                                                                                                //测试用c3
  { "A0:85:E3:43:6A:34", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin" },
  { "60:55:F9:79:6C:20", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin" },  //测试用lua c3
  { "98:3D:AE:E9:AD:B8", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin" },  //测试用s3
  { "F0:F5:BD:EA:0F:A8", "Valve01001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve01001.bin" },
  { "A0:85:E3:41:C2:D8", "Valve02001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve02001.bin" },
  { "A0:85:E3:42:D2:28", "Valve03001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve03001.bin" },
  { "A0:85:E3:44:8F:58", "Valve04001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve04001.bin" },
  { "A0:85:E3:42:6A:68", "Valve05001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve05001.bin" },
  { "A0:85:E3:43:22:4C", "Valve06001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve06001.bin" },
  { "A0:85:E3:42:6A:EC", "Valve07001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve07001.bin" },
  { "F0:F5:BD:EA:10:18", "Valve08001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve08001.bin" },
  { "A0:85:E3:42:ED:A0", "Valve09001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve09001.bin" },
  { "A0:85:E3:44:92:A8", "Valve10001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve10001.bin" },
  { "A0:85:E3:43:35:AC", "Valve11001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve11001.bin" },
  { "A0:85:E3:44:A4:EC", "Valve12001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve12001.bin" },
  { "A0:85:E3:42:5E:54", "Valve13001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve13001.bin" },
  { "A0:85:E3:42:E9:D0", "Valve14001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve14001.bin" },
  { "A0:85:E3:43:63:E8", "Valve16001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve16001.bin" },

};
const int numDevices = sizeof(deviceTable) / sizeof(deviceTable[0]);

unsigned long currentMillis = 0;


#define LED_PIN 4              // 定义LED引脚
const int OPtime = 17 * 1000;  // 电机开启关闭延时17s

// 按键相关定义
#define BUTTON_PIN 10  // 按钮连接的引脚

// 电机控制相关全局变量
bool ValveState = false;           //阀门状态
const int MotorR_AC = 0;           //AC电机反转
const int MotorF_AC = 1;           //正转
bool motorRunning = false;         // 电机运行状态
unsigned long motorStartTime = 0;  // 电机运行开始时间

//**************************************************//
// 时间检查配置
// int hour;
// int minute;
// int second;
int capture_interval = 60 * 1000;                              // 默认60秒获取一次
String get_url = "http://api.bemfa.com/api/time/now/?type=1";  //详见接入文档，type=1是只获取时间，type=2是获取日期和时间
long last_capture_millis = 0;
// 全局变量，用于控制是否已执行过凌晨重启
bool midnightRestartDone = false;
// 时间容忍范围（秒）
const int RESTART_TOLERANCE = 60;      // 1分钟容忍范围
const int TIME_CHECK_INTERVAL = 1000;  // 每秒检查一次
// 上一次检查时间
unsigned long lastTimeCheckMillis = 0;
int MAX_RECONNECT_ATTEMPTS = 5;  // WIFI最大重连次数
/////////////////////////////////
// 创建OneButton对象
OneButton button(BUTTON_PIN, false);

//最大字节数
#define MAX_PACKETSIZE 512
//设置心跳值30s
//#define KEEPALIVEATIME 10 * 1000
unsigned long KEEPALIVEATIME = 10 * 1000;
//设置上传速率2s（1s<=upDataTime<=60s）
#define upDataTime 2 * 1000


//tcp客户端相关初始化，默认即可
WiFiClient TCPclient;
String TcpClient_Buff = "";
unsigned int TcpClient_BuffIndex = 0;
unsigned long TcpClient_preTick = 0;
unsigned long preHeartTick = 0;     //心跳
unsigned long preTCPStartTick = 0;  //连接
bool preTCPConnected = false;
String sendMsg = "";  //向服务器发送信息
String getMsg = "";   //从服务器收信息
//////////////////////////////////////////

///LED控制///
int LEDState = 1;              // 当前LED状态：1=0.5s闪，2=常亮，3=1s闪一次，持续0.2s
unsigned long prevMillis = 0;  // 上一次时间记录
bool LEDOn = false;            // 当前LED开关状态
/////

///////////////////////-----WIFI------///////////////////////////
WiFiManager wm;                      // 创建WiFiManager对象
unsigned long previousMillis = 0;    // 保存上一次WiFi重试时间
bool isWiFiConnected = false;        // WiFi连接状态
unsigned long startAttemptTime = 0;  // WiFi连接尝试的起始时间
unsigned long lastReconnectAttempt = 0;
bool isConnecting = false;                     // 是否正在尝试连接WiFi
const unsigned long reconnectInterval = 5000;  // 5秒重连间隔
const char* apName = "";                       //ap名称

//////////////////////////////////////////////////////////////////////
// OTA相关配置
#define OTA_CHECK_INTERVAL 300000  // 检查更新的间隔时间(毫秒)
#define OTA_MAX_ATTEMPTS 3         // 最大尝试次数
#define OTA_TIMEOUT 60000          // OTA超时时间(毫秒)

// 存储OTA状态的首选项
Preferences otaPrefs;

// OTA状态枚举
enum OTAResult {
  OTA_SUCCESS,
  OTA_FAILED,
  OTA_IN_PROGRESS,
  OTA_NO_UPDATE
};

// OTA状态和重试计数
OTAResult otaStatus = OTA_SUCCESS;
int otaAttempts = 0;
unsigned long lastOTACheck = 0;



////////////////////////////////////////////////////////////////

// 初始化OTA功能
void initOTA() {
  otaPrefs.begin("ota", false);

  // 检查上一次OTA是否失败
  bool lastOTAFailed = otaPrefs.getBool("failed", false);
  int failedPartition = otaPrefs.getInt("failed_partition", 0);

  if (lastOTAFailed) {
    Serial.println("检测到上一次OTA失败，准备回滚...");
    otaPrefs.putBool("failed", false);  // 重置标志

    // 此处可以添加代码执行回滚操作
    // 例如，通过esp_ota_set_boot_partition()选择上一个好的分区
  }

  // 打印当前分区信息
  const esp_partition_t* runningPartition = esp_ota_get_running_partition();
  if (runningPartition != NULL) {
    Serial.printf("当前运行分区: %s (地址: 0x%08X, 大小: 0x%08X)\n",
                  runningPartition->label, runningPartition->address, runningPartition->size);
  } else {
    Serial.println("无法获取当前运行分区信息");
  }
}




///------------------TCP服务器处理相关----------------------------//
/*
  *发送数据到TCP服务器
 */
void sendtoTCPServer(String p) {

  if (!TCPclient.connected()) {
    Serial.println("Client is not readly");
    return;
  }
  TCPclient.print(p);
  Serial.println("发送消息：" + p);
  preHeartTick = millis();  //心跳计时开始，需要每隔60秒发送一次数据
}

void sendMessageToServer(const String& message) {
  String upstr = "";                                                                     // 存储最终上传的字符串
  upstr = "cmd=2&uid=" + UID + "&topic=" + TOPIC + "/set" + "&msg=" + message + "\r\n";  // 拼接上传数据，/set 防止自己收到自己的指令
    // 保存最后发送的消息
  lastSentMessage = upstr;
  sendtoTCPServer(upstr);  // 调用发送函数
  upstr = "";              // 清空变量
}


String inputString = "";  // 用于存储串口输入的字符串
void SerialSend() {
  while (Serial.available()) {    // 检查串口是否有数据
    char inChar = Serial.read();  // 读取一个字符
    if (inChar == '\n') {         // 如果接收到换行符
      sendtoTCPServer(inputString + "\r\n");
      inputString = "";
    } else {
      inputString += inChar;  // 将字符添加到字符串中
    }
  }
}

// ASK确认处理函数
bool CheckASK() {
  // 检查是否正在等待ASK确认
  if (!waitingForASK) return true;

  // 检查是否超时（1秒）
  if (millis() - askSendTime > 2000) {
    // 超时处理
    if (askRetryCount < MAX_ASK_RETRIES) {
      // 重新发送消息
      Serial.println("ASK确认超时，准备重发");
      sendtoTCPServer(lastSentMessage);
      delay(1000);
      askSendTime = millis();
      askRetryCount++;
      return false;
    } else {
      // 重试次数超过限制
      Serial.println("ASK确认失败，已达最大重试次数");
      waitingForASK = false;
      askRetryCount = 0;
      return false;
    }
  }

  // 检查是否收到确认消息
  if (TcpClient_Buff.indexOf("cmd=2&res=1") != -1) {
    Serial.println("收到ASK确认");
    waitingForASK = false;
    askRetryCount = 0;
    TcpClient_Buff = "";  // 清空缓存
    return true;
  }

  return false;
}

/*
  *初始化和服务器建立连接
*/
void startTCPClient() {
  if (TCPclient.connect(TCP_SERVER_ADDR, atoi(TCP_SERVER_PORT))) {
    Serial.print("\nConnected to server:");
    Serial.printf("%s:%d\r\n", TCP_SERVER_ADDR, atoi(TCP_SERVER_PORT));

    String tcpTemp = "";                                        //初始化字符串
    tcpTemp = "cmd=1&uid=" + UID + "&topic=" + TOPIC + "\r\n";  //构建订阅指令
    sendtoTCPServer(tcpTemp);                                   //发送订阅指令
    tcpTemp = "";                                               //清空

    preTCPConnected = true;
    TCPclient.setNoDelay(true);
    LEDState = 3;
  } else {
    Serial.print("Failed connected to server:");
    Serial.println(TCP_SERVER_ADDR);
    TCPclient.stop();
    preTCPConnected = false;
    LEDState = 1;
  }
  preTCPStartTick = millis();
}

/*
  * 检查与TCP服务器的连接状态并重连
*/
void checkTCPConnection() {
  if (!TCPclient.connected()) {  // 断开重连
    if (preTCPConnected == true) {
      preTCPConnected = false;
      preTCPStartTick = millis();
      Serial.println();
      Serial.println("TCP Client disconnected.");
      TCPclient.stop();
    } else if (millis() - preTCPStartTick > 1 * 1000)  // 重新连接
      startTCPClient();
  } else {
    if (millis() - preHeartTick >= KEEPALIVEATIME) {  // 保持心跳
      preHeartTick = millis();
      // Serial.println("--Keep alive:");
      sendtoTCPServer("cmd=0&msg=keep\r\n");
    }
  }
}

/*
  * 处理从TCP服务器接收到的数据
*/
void handleReceivedData() {
  while (TCPclient.available()) {  // 使用while循环读取所有数据
    char c = TCPclient.read();
    TcpClient_Buff += c;
    TcpClient_BuffIndex++;
    TcpClient_preTick = millis();

    if (TcpClient_BuffIndex >= MAX_PACKETSIZE - 1) {
      TcpClient_BuffIndex = MAX_PACKETSIZE - 2;
      break;  // 缓冲区满时退出
    }
  }

  if ((TcpClient_Buff.length() >= 1) && (millis() - TcpClient_preTick >= 200)) {  // data ready
    //TCPclient.flush();
    Serial.print("接收到信息: ");
    TcpClient_Buff.trim();           // 去掉首位空格
    Serial.println(TcpClient_Buff);  // 打印接收到的消息
    String getTopic = "";

    if (TcpClient_Buff.indexOf("cmd=2&res=1") != -1) {  //确认信息检查
      // 如果正在等待ASK确认，则标记为成功
      Serial.println("收到ask回复");
      waitingForASK = false;
      askRetryCount = 0;
    }

    if (TcpClient_Buff.length() > 15) {
      int topicIndex = TcpClient_Buff.indexOf("&topic=");
      if (topicIndex != -1) {
        topicIndex += 7;
        int msgIndex = TcpClient_Buff.indexOf("&msg=", topicIndex);  // 从topic位置后查找
        if (msgIndex != -1) {
          getTopic = TcpClient_Buff.substring(topicIndex, msgIndex);
          getMsg = TcpClient_Buff.substring(msgIndex + 5);
        } else {
          Serial.println("Error: &msg= not found");
          getMsg = "";  // 显式清空
        }
      } else {
        Serial.println("Error: &topic= not found");
        getMsg = "";
      }
    }

    if (getMsg == "on") {  // 如果是消息==打开
      MotorOn_AC();
      sendMessageToServer("正在动作中");
      preferences.end();
    } else if (getMsg == "off") {  // 如果是消息==关闭
      MotorOff_AC();
      sendMessageToServer("正在动作中");
      preferences.end();
    } else if (getMsg == "update") {  //OTA命令
      sendMessageToServer("<<<Updating>>>");
      updateBin();
    } else if (getMsg == "Version") {
      sendMessageToServer(SoftVersion);
    } else if (getMsg == "restart") {
      sendMessageToServer("执行重启，倒计时5s");
      delay(5000);
      ESP.restart();
    } else if (getMsg == "CheckWifi") {
      String ssid = WiFi.SSID();
      IPAddress ip = WiFi.localIP();
      String ipStr = ip.toString();  // 将IPAddress转换为String
      String macAddress = WiFi.macAddress();
      int rssi = WiFi.RSSI();
      String rssiString = String(rssi);
      sendMessageToServer("Connected to=" + ssid);
      sendMessageToServer("RSSI = " + rssiString + "dBm");
      sendMessageToServer("IP=" + ipStr);
      sendMessageToServer("MAC=" + macAddress);
    } else if (getMsg == "RSSI") {
      RSSIScan();  // 扫描周围wifi强度
    } else if (getMsg == "CheckState") {
      if (ValveState == true) {
        sendMessageToServer("阀门已开启");
      } else {
        sendMessageToServer("阀门已关闭");
      }
    } else if (getMsg == "PCB") {
      sendMessageToServer(PCBVersion);
    }
    setConfig(getMsg);
    getMsg.clear();  // 清空getMsg
    TcpClient_Buff = "";
    TcpClient_BuffIndex = 0;
  }
}


///////////////////////时间类函数
class TimeManager {
private:
  // 时间相关变量
  int hour = 0;
  int minute = 0;
  int second = 0;

  // 网络时间同步相关
  unsigned long lastNetworkSyncMillis = 0;
  unsigned long lastLocalUpdateMillis = 0;
  unsigned long networkSyncTime = 0;  // 网络同步时的millis()

  // 同步间隔和更新频率
  const unsigned long NETWORK_SYNC_INTERVAL = 60000;  // 60秒同步一次
  const unsigned long LOCAL_UPDATE_INTERVAL = 1000;   // 每秒更新

  // 网络时间同步标志
  bool isNetworkTimeSynced = false;

public:
  // 从网络同步时间
  bool syncTimeFromNetwork() {
    HTTPClient http;
    http.begin(get_url);  // 你的时间获取URL

    int httpResponseCode = http.GET();

    if (httpResponseCode == 200) {
      String response = http.getString();

      // 解析时间 格式：HH:MM:SS
      sscanf(response.c_str(), "%d:%d:%d", &hour, &minute, &second);

      // 记录同步时的系统时间
      networkSyncTime = millis();
      lastNetworkSyncMillis = networkSyncTime;

      Serial.printf("网络同步时间：%02d:%02d:%02d\n", hour, minute, second);

      isNetworkTimeSynced = true;
      http.end();
      return true;
    } else {
      Serial.println("网络时间同步失败");
      http.end();
      return false;
    }
  }

  // 本地时间更新
  void updateLocalTime() {
    unsigned long currentMillis = millis();

    // 检查是否已经同步过网络时间
    if (!isNetworkTimeSynced) return;

    // 每秒更新一次本地时间
    if (currentMillis - lastLocalUpdateMillis >= LOCAL_UPDATE_INTERVAL) {
      lastLocalUpdateMillis = currentMillis;

      // 计算从网络同步到现在经过的秒数
      unsigned long elapsedSeconds = (currentMillis - networkSyncTime) / 1000;

      // 计算新的时间
      int totalSeconds = (hour * 3600 + minute * 60 + second + elapsedSeconds) % 86400;

      hour = totalSeconds / 3600;
      minute = (totalSeconds % 3600) / 60;
      second = totalSeconds % 60;
    }

    // 定期网络同步
    if (currentMillis - lastNetworkSyncMillis >= NETWORK_SYNC_INTERVAL) {
      syncTimeFromNetwork();
    }
  }

  // 获取当前时间字符串
  String getFormattedTime() {
    char buffer[10];
    snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", hour, minute, second);
    return String(buffer);
  }

  // 获取当前小时
  int getHour() const {
    return hour;
  }
  // 获取当前分钟
  int getMinute() const {
    return minute;
  }
  // 获取当前秒数
  int getSecond() const {
    return second;
  }
  // 检查是否同步
  bool isTimeSynced() const {
    return isNetworkTimeSynced;
  }
};

// 全局时间管理器
TimeManager timeManager;


// 修改原有的OnTimeTask函数以使用新的时间管理器
void OnTimeTask() {
  // 使用timeManager获取当前时间
  int currentHour = timeManager.getHour();
  int currentMinute = timeManager.getMinute();
  int currentSecond = timeManager.getSecond();

  // 任务1：凌晨3点重启逻辑
  static bool midnightRestartDone = false;
  if (currentHour == 4 && currentMinute == 0 && currentSecond >= 0 && currentSecond < 5) {
    if (!midnightRestartDone) {
      delay(1000);
      ESP.restart();
      midnightRestartDone = true;
    }
  } else if (currentHour != 4 || currentMinute != 0) {
    midnightRestartDone = false;
  }

  // 任务2：特定时间段设置参数
  if ((currentHour > 11 && currentHour < 18)) {
    if (MAX_RECONNECT_ATTEMPTS != 3) {
      MAX_RECONNECT_ATTEMPTS = 3;
    } else if (KEEPALIVEATIME != 20 * 1000) {  //在11点到17点之间心跳间隔为20s
      KEEPALIVEATIME = 20 * 1000;
    }
  } else {
    if (MAX_RECONNECT_ATTEMPTS != 5) {
      MAX_RECONNECT_ATTEMPTS = 5;
    } else if (KEEPALIVEATIME != 50 * 1000) {  //在其余时间心跳间隔为50s
      KEEPALIVEATIME = 50 * 1000;
    }
  }
}




/**************************************************************************
                                 WIFI
***************************************************************************/

void Wifi_Enter_APMode() {
  Serial.println("Entering AP mode for configuration...");

  // 断开当前WiFi连接
  WiFi.disconnect();
  delay(100);

  // 清除已保存的WiFi配置
  wm.resetSettings();

  // 根据MAC地址生成AP名称
  String macAddress = WiFi.macAddress();
  String apNameStr = "ESP32_Valve_AP_" + macAddress.substring(macAddress.length() - 8);  // 使用MAC地址后8位
  apName = apNameStr.c_str();                                                            // 将String转换为const char*

  // 启动WiFiManager配置界面
  boolean res;
  res = wm.startConfigPortal(apName);

  if (!res) {
    Serial.println("Failed to connect and hit timeout");
    delay(3000);
    // 重启设备
    ESP.restart();
  } else {
    Serial.println("Connected to new WiFi network");
    // 保存新的WiFi配置
    WiFi.softAPdisconnect(true);
    WiFi.disconnect();
    delay(100);
    // **使用用户配置的SSID和密码**
    DEFAULT_STASSID = wm.getWiFiSSID();
    DEFAULT_STAPSW = wm.getWiFiPass();
    saveWiFiCredentials(DEFAULT_STASSID, DEFAULT_STAPSW);
    WiFi.begin(DEFAULT_STASSID.c_str(), DEFAULT_STAPSW.c_str());
    startAttemptTime = millis();
    lastReconnectAttempt = millis();
    isConnecting = true;
    Serial.println("Attempting to connect to new WiFi...");
    LEDState = 2;  // 设置LED状态为常亮
  }
}

// WiFi连接状态枚举
enum WiFiStatus {
  WIFI_DISCONNECTED,
  WIFI_CONNECTING,
  WIFI_CONNECTED
};

// 用于存储先前有效的WiFi凭证
String previousSSID;
String previousPassword;

class WiFiConnectionManager {
private:
  // WiFi连接配置
  const unsigned long CONNECT_TIMEOUT = 10000;    // 连接超时时间
  const unsigned long RECONNECT_INTERVAL = 5000;  // 重连间隔
  // const int MAX_RECONNECT_ATTEMPTS = 5;           // 最大重连次数

  // 状态变量
  WiFiStatus currentStatus = WIFI_DISCONNECTED;
  unsigned long lastConnectAttempt = 0;
  unsigned long connectionStartTime = 0;
  int reconnectAttempts = 0;

  // LED状态指示
  void updateLEDStatus() {
    switch (currentStatus) {
      case WIFI_DISCONNECTED:
        LEDState = 1;  // 快速闪烁
        break;
      case WIFI_CONNECTING:
        LEDState = 2;  // 常亮
        break;
      case WIFI_CONNECTED:
        LEDState = 3;  // 慢闪
        break;
    }
  }

  // 退避算法计算重连间隔
  unsigned long calculateBackoffDelay(int attempts) {
    // 指数退避算法
    return min(
             RECONNECT_INTERVAL * (1UL << attempts),
             RECONNECT_INTERVAL * 64)
           + random(0, 500);
  }

public:
  // 尝试连接WiFi
  void connect(const String& ssid, const String& password) {
    if (currentStatus == WIFI_CONNECTING) return;

    WiFi.disconnect();
    WiFi.begin(ssid.c_str(), password.c_str());

    currentStatus = WIFI_CONNECTING;
    connectionStartTime = millis();
    reconnectAttempts++;

    updateLEDStatus();

    Serial.printf("连接WiFi: %s (尝试 %d)\n", ssid.c_str(), reconnectAttempts);
  }

  // 周期性检查WiFi连接状态
  void update() {
    switch (currentStatus) {
      case WIFI_DISCONNECTED:
        // 如果距离上次连接尝试已经过去足够长时间，则尝试重连
        if (millis() - lastConnectAttempt >= calculateBackoffDelay(reconnectAttempts)) {
          connect(DEFAULT_STASSID, DEFAULT_STAPSW);
          lastConnectAttempt = millis();
        }
        break;

      case WIFI_CONNECTING:
        // 检查连接状态
        if (WiFi.status() == WL_CONNECTED) {
          currentStatus = WIFI_CONNECTED;
          reconnectAttempts = 0;

          Serial.println("WiFi连接成功");
          Serial.print("IP地址: ");
          Serial.println(WiFi.localIP());
          timeManager.syncTimeFromNetwork();
          // 启动TCP客户端
          startTCPClient();
        }
        // 连接超时处理
        else if (millis() - connectionStartTime > CONNECT_TIMEOUT) {
          currentStatus = WIFI_DISCONNECTED;

          if (reconnectAttempts >= MAX_RECONNECT_ATTEMPTS) {
            Serial.println("WiFi连接失败，重启设备");
            ESP.restart();
          }
        }
        break;

      case WIFI_CONNECTED:
        // 检查连接是否断开
        if (WiFi.status() != WL_CONNECTED) {
          currentStatus = WIFI_DISCONNECTED;
          Serial.println("WiFi连接已断开");
        }
        break;
    }

    // 更新LED状态
    updateLEDStatus();
  }

  // 获取当前连接状态
  WiFiStatus getStatus() const {
    return currentStatus;
  }

  // 手动触发重连
  void forceReconnect() {
    currentStatus = WIFI_DISCONNECTED;
    reconnectAttempts = 0;
  }
};

// 全局WiFi连接管理器
WiFiConnectionManager wifiManager;


void saveWiFiCredentials(const String& ssid, const String& password) {
  Preferences preferences;
  preferences.begin("wifi", false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", password);
  preferences.end();
}

bool loadWiFiCredentials(String& ssid, String& password) {
  Preferences preferences;
  preferences.begin("wifi", true);
  ssid = preferences.getString("ssid", "");
  password = preferences.getString("password", "");
  preferences.end();
  return !ssid.isEmpty() && !password.isEmpty();
}

void setConfig(const String& getMsg) {
  // 创建一个可变的副本
  String msg = getMsg;

  // 移除双引号
  msg.replace("\"", "");

  // 分割字符串
  int index1 = msg.indexOf(' ');

  if (index1 != -1) {
    String command = msg.substring(0, index1);

    if (command == "SET") {
      int index2 = msg.indexOf(' ', index1 + 1);
      int index3 = msg.indexOf(' ', index2 + 1);

      if (index2 != -1 && index3 != -1) {
        String configType = msg.substring(index1 + 1, index2);
        String ssid = msg.substring(index2 + 1, index3);
        String password = msg.substring(index3 + 1);

        if (configType == "WIFI") {
          Serial.print("Setting WiFi SSID: ");
          Serial.println(ssid);
          Serial.print("Setting WiFi Password: ");
          Serial.println(password);

          // 保存新的WiFi凭证
          saveWiFiCredentials(ssid, password);

          // 更新默认的WiFi信息
          DEFAULT_STASSID = ssid.c_str();
          DEFAULT_STAPSW = password.c_str();
          // 尝试连接新的WiFi
          WiFi.disconnect();
          WiFi.begin(DEFAULT_STASSID, DEFAULT_STAPSW);

        } else {
          //Serial.println("Invalid command format.");
        }
      } else {
        //Serial.println("Invalid command format.");
      }
    } else {
      // 命令不是SET，直接略过
      //Serial.println("Command ignored as it does not start with SET.");
    }
  } else {
    //Serial.println("Invalid command format.");
  }
}



void RSSIScan() {
  int n = WiFi.scanNetworks();

  if (n == 0) {
    Serial.println("没有找到任何网络");
  } else {
    Serial.print("发现 ");
    Serial.print(n);
    Serial.println(" 个网络");

    for (int i = 0; i < n; ++i) {
      // 获取SSID和信号强度
      String ssid = WiFi.SSID(i);
      int rssi = WiFi.RSSI(i);

      // 拼接信息
      String message = "SSID: " + ssid + ", RSSI: " + String(rssi) + " dBm";

      // 发送信息到服务器
      sendMessageToServer(message);

      // 延迟100毫秒
      delay(100);
    }
  }

  Serial.println("");
}



////////////////////////AC版控制////////////////////////////////////////////////////
//
// 电机开关
void MotorOn_AC() {
  // 启动电机并记录启动时间
  digitalWrite(MotorF_AC, HIGH);
  digitalWrite(MotorR_AC, LOW);
  motorStartTime = millis();  // 记录当前时间
  ValveState = true;
  motorRunning = true;  // 标记电机正在运行
  preferences.putBool(PREF_State, ValveState);
}

void MotorOff_AC() {
  // 启动电机并记录启动时间
  digitalWrite(MotorR_AC, HIGH);
  digitalWrite(MotorF_AC, LOW);
  //sendMessageToServer("<<<GetMsg_Off>>>");
  motorStartTime = millis();  // 记录当前时间
  ValveState = false;
  motorRunning = true;  // 标记电机正在运行
  preferences.putBool(PREF_State, ValveState);
}

//开启时间监测
void Motorruntime() {
  // 检查电机运行时间，并非阻塞关闭
  if (motorRunning && millis() - motorStartTime >= OPtime) {
    digitalWrite(MotorF_AC, LOW);  // 正向关闭
    digitalWrite(MotorR_AC, LOW);  // 反向关闭
    Serial.println("电机关闭");

    if (ValveState == true) {
      sendMessageToServer("阀门已开启");
    } else {
      sendMessageToServer("阀门已关闭");
    }

    // 设置等待ASK标志
    waitingForASK = true;
    askSendTime = millis();
    askRetryCount = 0;

    // 保存当前阀门状态到偏好设置
    preferences.begin("valve", false);
    preferences.putBool("state", ValveState);
    preferences.end();

    motorRunning = false;
  }
}

//LED闪灯
void LEDBlink() {
  currentMillis = millis();  // 获取当前时间

  switch (LEDState) {
    case 1:  // 0.5s亮，0.5s灭
      if (currentMillis - prevMillis >= 500) {
        prevMillis = currentMillis;
        LEDOn = !LEDOn;  // 切换LED状态
        digitalWrite(LED_PIN, LEDOn ? HIGH : LOW);
      }
      break;

    case 2:  // 常亮
      digitalWrite(LED_PIN, HIGH);
      break;

    case 3:         // 1s周期闪一次，持续0.2s
      if (LEDOn) {  // LED亮起状态
        if (currentMillis - prevMillis >= 200) {
          prevMillis = currentMillis;
          LEDOn = false;  // 灭灯
          digitalWrite(LED_PIN, LOW);
        }
      } else {  // LED熄灭状态
        if (currentMillis - prevMillis >= 800) {
          prevMillis = currentMillis;
          LEDOn = true;  // 亮灯
          digitalWrite(LED_PIN, HIGH);
        }
      }
      break;

    default:  // 默认灭灯
      digitalWrite(LED_PIN, LOW);
      LEDOn = false;
      break;
  }
}


void updateBin() {
  Serial.println("开始OTA升级...");
  LEDState = 2;  // 升级中LED状态

  // 保存当前分区信息，用于回滚
  const esp_partition_t* currentPartition = esp_ota_get_running_partition();
  if (currentPartition == NULL) {
    Serial.println("错误：无法获取当前运行分区");
    sendMessageToServer("OTA失败：无法获取当前分区");
    return;
  }

  Serial.printf("当前运行分区: %s (地址: 0x%08X, 大小: 0x%08X)\n",
                currentPartition->label, currentPartition->address, currentPartition->size);

  // 确定目标更新分区 - 使用更健壮的查找方法
  const esp_partition_t* targetPartition = NULL;

  // 尝试通过标签查找
  if (strcmp(currentPartition->label, "app0") == 0) {
    targetPartition = esp_partition_find_first(ESP_PARTITION_TYPE_APP,
                                               (esp_partition_subtype_t)1, NULL);
    if (targetPartition == NULL) {
      // 备用查找方法：通过地址范围
      Serial.println("尝试通过地址查找目标分区...");
      esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP,
                                                       ESP_PARTITION_SUBTYPE_ANY, NULL);
      while (it != NULL) {
        const esp_partition_t* part = esp_partition_get(it);
        if (part->address == 0x1F0000) {  // 根据您的分区表，app1起始地址为0x1F0000
          targetPartition = part;
          break;
        }
        it = esp_partition_next(it);
      }
      esp_partition_iterator_release(it);
    }
  } else {
    targetPartition = esp_partition_find_first(ESP_PARTITION_TYPE_APP,
                                               (esp_partition_subtype_t)0, NULL);
    if (targetPartition == NULL) {
      // 备用查找方法：通过地址范围
      Serial.println("尝试通过地址查找目标分区...");
      esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP,
                                                       ESP_PARTITION_SUBTYPE_ANY, NULL);
      while (it != NULL) {
        const esp_partition_t* part = esp_partition_get(it);
        if (part->address == 0x10000) {  // app0起始地址
          targetPartition = part;
          break;
        }
        it = esp_partition_next(it);
      }
      esp_partition_iterator_release(it);
    }
  }

  if (targetPartition == NULL) {
    Serial.println("错误：无法找到目标更新分区");
    sendMessageToServer("OTA失败：无法找到目标分区");

    // 打印所有可用分区信息，用于调试
    Serial.println("可用分区列表：");
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY,
                                                     ESP_PARTITION_SUBTYPE_ANY, NULL);
    while (it != NULL) {
      const esp_partition_t* part = esp_partition_get(it);
      Serial.printf("  名称: %s, 类型: %d, 子类型: %d, 地址: 0x%08X, 大小: 0x%08X\n",
                    part->label, part->type, part->subtype, part->address, part->size);
      it = esp_partition_next(it);
    }
    esp_partition_iterator_release(it);

    return;
  }

  Serial.printf("目标更新分区: %s (地址: 0x%08X, 大小: 0x%08X)\n",
                targetPartition->label, targetPartition->address, targetPartition->size);

  // 创建WiFi客户端
  // WiFiClientSecure client;
  WiFiClient UpdateClient;
  //client.setInsecure(); // 不验证SSL证书，简化测试

  // 声明Preferences对象，避免跨case初始化问题
  Preferences prefs;

  // 开始OTA更新
  t_httpUpdate_return ret = httpUpdate.update(UpdateClient, upUrl, targetPartition->label);  //FUCKK
  //t_httpUpdate_return ret = httpUpdate.update(UpdateClient, upUrl);
  switch (ret) {
    case HTTP_UPDATE_FAILED:
      Serial.printf("OTA失败 (%d): %s\n", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
      sendMessageToServer("OTA失败");

      // 标记OTA失败状态
      prefs.begin("ota", false);
      prefs.putBool("last_attempt_failed", true);
      prefs.end();

      break;

    case HTTP_UPDATE_NO_UPDATES:
      Serial.println("没有可用更新");
      sendMessageToServer("没有可用更新");
      break;

    case HTTP_UPDATE_OK:
      Serial.println("OTA成功，重启后将使用新固件");
      sendMessageToServer("OTA成功，重启中...");

      // 清除失败标记
      prefs.begin("ota", false);
      prefs.putBool("last_attempt_failed", false);
      prefs.end();

      // 延迟后重启
      delay(2000);
      ESP.restart();
      break;
  }
}


// 按键点击一次的处理函数（A程序）
void handleSingleClick() {
  Serial.println("单击：开启阀门");
  MotorOn_AC();
}

// 按键双击的处理函数（B程序）
void handleDoubleClick() {
  Serial.println("双击：关闭阀门");
  MotorOff_AC();
}

// 长按超过5秒的处理函数（C程序）
void handleLongPress() {
  Serial.println("长按：进入AP模式");
  Wifi_Enter_APMode();
}


// 初始化，相当于main 函数
void setup() {
  Serial.begin(115200);

  // 设置最大发射功率（单位：dBm）
  esp_wifi_set_max_tx_power(20);  // 设置为20 dBm

  // 获取MAC地址
  String macStr = WiFi.macAddress();
  // 查找对应的TOPIC和upUrl
  bool found = false;
  for (int i = 0; i < numDevices; i++) {
    if (deviceTable[i].macAddress.equals(macStr)) {
      TOPIC = deviceTable[i].TOPIC;
      upUrl = deviceTable[i].upUrl;
      Serial.print("Device Info - TOPIC: ");
      Serial.println(TOPIC);
      Serial.print("upUrl: ");
      Serial.println(upUrl);
      found = true;
      break;
    }
  }
  if (!found) {
    Serial.println("No device found with this MAC address.");
    TOPIC = "";
    upUrl = "";
  }
  ////////////根据本机mac地址设置对应的topic和upUrl

  pinMode(BUTTON_PIN, INPUT_PULLDOWN);  // 按键配置为内部下拉
  pinMode(MotorR_AC, OUTPUT);
  digitalWrite(MotorR_AC, LOW);
  pinMode(MotorF_AC, OUTPUT);
  digitalWrite(MotorF_AC, LOW);
  pinMode(LED_PIN, OUTPUT);


  // 禁用WiFiManager自动AP模式
  wm.setConfigPortalTimeout(240);  // AP模式超时时间设置为60秒
  wm.setWiFiAutoReconnect(false);  // 禁用自动AP模式
  startAttemptTime = millis();     // 记录连接开始时间

  // 尝试加载已保存的WiFi凭证
  String savedSSID, savedPassword;
  if (loadWiFiCredentials(savedSSID, savedPassword)) {
    DEFAULT_STASSID = savedSSID;
    DEFAULT_STAPSW = savedPassword;
    Serial.println("Loaded saved WiFi credentials.");
  } else {
    Serial.println("No saved WiFi credentials found.");
  }
  // 配置按键事件
  // 单击事件
  button.attachClick(handleSingleClick);
  // 双击事件
  button.attachDoubleClick(handleDoubleClick);
  // 长按事件（超过5秒）
  button.attachLongPressStart(handleLongPress);
  // 设置长按判定时间为5秒（5000毫秒）
  button.setPressTicks(5000);

  // 初始化 Preferences
  // 打开偏好设置存储，命名空间为"valve"
  preferences.begin("valve", false);

  // 读取保存的阀门状态，默认为false
  ValveState = preferences.getBool("state", false);

  // 关闭偏好设置存储
  preferences.end();
  initOTA();
}

//循环
void loop() {
  // 周期性更新WiFi连接状态
  wifiManager.update();

  // 其他业务逻辑
  if (wifiManager.getStatus() == WIFI_CONNECTED) {
    // 执行需要网络连接的任务
    checkTCPConnection();
  }

  CheckASK();
  handleReceivedData();  // 处理接收的数据
  Motorruntime();        // 电机运行逻辑
  LEDBlink();            // LED闪烁逻辑
  setConfig(getMsg);     //在线调整设置
  timeManager.updateLocalTime();
  OnTimeTask();  // 时间相关任务
  button.tick();
  SerialSend();
}

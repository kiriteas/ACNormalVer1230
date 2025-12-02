#pragma once

#include <Arduino.h>

// 服务器配置（不可随意修改）
#define TCP_SERVER_ADDR "bemfa.com"
#define TCP_SERVER_PORT "8344"

// 默认 WiFi 信息
extern String DEFAULT_STASSID;
extern String DEFAULT_STAPSW;

// 版本信息
extern const String SoftVersion;
extern const String PCBVersion;

// Preferences 键名
extern const char* PREF_State;

// 设备表
struct DeviceInfo {
  String macAddress;
  String TOPIC;
  String upUrl;
};

extern String UID;
extern String TOPIC;
extern String upUrl;
extern const DeviceInfo deviceTable[];
extern const int numDevices;

// IO 与时间相关配置
constexpr int LED_PIN = 4;
constexpr int BUTTON_PIN = 10;
constexpr int MotorR_AC = 0;
constexpr int MotorF_AC = 1;
constexpr int OPtime = 17 * 1000;  // 电机动作 17s

// 重连与心跳
extern unsigned long KEEPALIVEATIME;
extern int MAX_RECONNECT_ATTEMPTS;
extern const int MAX_ASK_RETRIES;

// 时间同步配置
extern int capture_interval;
extern String get_url;

#include "AppConfig.h"

// 默认 WiFi 账号
String DEFAULT_STASSID = "You2";
String DEFAULT_STAPSW = "wjzzjlhyxq704";

// 版本信息
const String SoftVersion = "2.3.0";
const String PCBVersion = "阀门动作器控制板WIFI——Ver0.3-23.11.2024";

// 偏好设置键名
const char* PREF_State = "ValveState";

// ASK 机制
const int MAX_ASK_RETRIES = 4;

// 时间同步
int capture_interval = 60 * 1000;
String get_url = "http://api.bemfa.com/api/time/now/?type=1";

// 设备标识
String UID = "0ebfa814883b45ecb5fa43ac9289a4fa";  // 核对用户私钥
String TOPIC;
String upUrl;

// 心跳与重连
unsigned long KEEPALIVEATIME = 10 * 1000;
int MAX_RECONNECT_ATTEMPTS = 5;

const DeviceInfo deviceTable[] = {
    {"98:3D:AE:A9:2E:00", "apptest001", "http://bin.bemfa.com/b/3BcMGViZmE4MTQ4ODNiNDVlY2I1ZmE0M2FjOTI4OWE0ZmE=apptest001.bin"},
    {"F0:F5:BD:EA:0F:E8", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin"},
    {"D8:3B:DA:E6:C3:BC", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin"},
    {"A0:85:E3:43:6A:34", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin"},
    {"60:55:F9:79:6C:20", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin"},
    {"98:3D:AE:E9:AD:B8", "test001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=test001.bin"},
    {"F0:F5:BD:EA:0F:A8", "Valve01001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve01001.bin"},
    {"A0:85:E3:41:C2:D8", "Valve02001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve02001.bin"},
    {"A0:85:E3:42:D2:28", "Valve03001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve03001.bin"},
    {"A0:85:E3:44:8F:58", "Valve04001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve04001.bin"},
    {"A0:85:E3:42:6A:68", "Valve05001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve05001.bin"},
    {"A0:85:E3:42:6A:EC", "Valve07001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve07001.bin"},
    {"F0:F5:BD:EA:10:18", "Valve08001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve08001.bin"},
    {"A0:85:E3:42:ED:A0", "Valve09001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve09001.bin"},
    {"A0:85:E3:44:92:A8", "Valve10001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve10001.bin"},
    {"A0:85:E3:43:35:AC", "Valve11001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve11001.bin"},
    {"A0:85:E3:44:A4:EC", "Valve12001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve12001.bin"},
    {"A0:85:E3:42:5E:54", "Valve13001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve13001.bin"},
    {"A0:85:E3:42:E9:D0", "Valve14001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve14001.bin"},
    {"A0:85:E3:43:63:E8", "Valve16001", "http://bin.bemfa.com/b/3BcNWJkZmFlZmE5YjQxNDQwMmIwNTM2NTBjOWUwY2Y4ODI=Valve16001.bin"},
};

const int numDevices = sizeof(deviceTable) / sizeof(deviceTable[0]);

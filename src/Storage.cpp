#include "Storage.h"

#include <Preferences.h>

namespace Storage {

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

void saveValveState(bool state) {
  Preferences preferences;
  preferences.begin("valve", false);
  preferences.putBool("state", state);
  preferences.end();
}

bool loadValveState(bool& state) {
  Preferences preferences;
  preferences.begin("valve", true);
  state = preferences.getBool("state", false);
  preferences.end();
  return true;
}

void markOtaFailed(bool failed) {
  Preferences prefs;
  prefs.begin("ota", false);
  prefs.putBool("last_attempt_failed", failed);
  prefs.end();
}

bool lastOtaFailed() {
  Preferences prefs;
  prefs.begin("ota", true);
  bool failed = prefs.getBool("last_attempt_failed", false);
  prefs.end();
  return failed;
}

}  // namespace Storage

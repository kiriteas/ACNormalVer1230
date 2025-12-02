#include "OtaService.h"

#include <HTTPUpdate.h>
#include <WiFiClient.h>
#include <esp_ota_ops.h>

#include "Storage.h"

void OtaService::begin() {
  // 打印当前运行分区信息
  const esp_partition_t* runningPartition = esp_ota_get_running_partition();
  if (runningPartition != nullptr) {
    Serial.printf("当前运行分区: %s (地址: 0x%08X, 大小: 0x%08X)\n",
                  runningPartition->label, runningPartition->address, runningPartition->size);
  } else {
    Serial.println("无法获取当前运行分区信息");
  }
}

void OtaService::logPartitions() {
  Serial.println("可用分区列表:");
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY,
                                                   ESP_PARTITION_SUBTYPE_ANY, nullptr);
  while (it != nullptr) {
    const esp_partition_t* part = esp_partition_get(it);
    Serial.printf("  名称: %s, 类型: %d, 子类: %d, 地址: 0x%08X, 大小: 0x%08X\n",
                  part->label, part->type, part->subtype, part->address, part->size);
    it = esp_partition_next(it);
  }
  esp_partition_iterator_release(it);
}

void OtaService::updateFirmware(const String& url, const std::function<void(const String&)>& notify) {
  Serial.println("开始OTA升级...");

  const esp_partition_t* currentPartition = esp_ota_get_running_partition();
  if (currentPartition == nullptr) {
    Serial.println("无法获取当前运行分区");
    if (notify) notify("OTA失败：无法获取当前分区");
    return;
  }

  Serial.printf("当前运行分区: %s (地址: 0x%08X, 大小: 0x%08X)\n",
                currentPartition->label, currentPartition->address, currentPartition->size);

  const esp_partition_t* targetPartition = nullptr;
  if (strcmp(currentPartition->label, "app0") == 0) {
    targetPartition = esp_partition_find_first(ESP_PARTITION_TYPE_APP,
                                               static_cast<esp_partition_subtype_t>(1), nullptr);
  } else {
    targetPartition = esp_partition_find_first(ESP_PARTITION_TYPE_APP,
                                               static_cast<esp_partition_subtype_t>(0), nullptr);
  }

  if (targetPartition == nullptr) {
    Serial.println("无法找到目标更新分区");
    logPartitions();
    if (notify) notify("OTA失败：未找到目标分区");
    return;
  }

  WiFiClient updateClient;
  t_httpUpdate_return ret = httpUpdate.update(updateClient, url, targetPartition->label);

  switch (ret) {
    case HTTP_UPDATE_FAILED:
      Serial.printf("OTA失败 (%d): %s\n", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
      Storage::markOtaFailed(true);
      if (notify) notify("OTA失败");
      break;

    case HTTP_UPDATE_NO_UPDATES:
      Serial.println("没有可用更新");
      if (notify) notify("没有可用更新");
      break;

    case HTTP_UPDATE_OK:
      Serial.println("OTA成功，重启后使用新固件");
      Storage::markOtaFailed(false);
      if (notify) notify("OTA成功，重启中...");
      delay(2000);
      ESP.restart();
      break;
  }
}

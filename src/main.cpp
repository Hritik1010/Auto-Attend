#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <map>

static BLEUUID serviceUUID((uint16_t)0xAA01); // Common service UUID

// Timing settings
const unsigned long absenceThreshold = 5000;   // 5 seconds
const unsigned long printInterval = 10000;     // Print updates every 10 sec
unsigned long lastPrintTime = 0;

// Track multiple devices: { device address → (name, lastSeen) }
struct DeviceInfo {
  String name;
  unsigned long lastSeen;
};
std::map<String, DeviceInfo> devices;

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
public:
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    if (advertisedDevice.isAdvertisingService(serviceUUID)) {
      String addr = advertisedDevice.getAddress().toString().c_str();
      String name = advertisedDevice.getName().c_str();
      if (name == "") name = "Unknown";

      // Update or add the device
      devices[addr] = { name, millis() };

      Serial.print("✅ Detected: ");
      Serial.print(name);
      Serial.print(" (");
      Serial.print(addr);
      Serial.println(")");
    }
  }
};

MyAdvertisedDeviceCallbacks myCallback;

void setup() {
  Serial.begin(115200);
  Serial.println("🔍 Starting BLE scanner...");
  BLEDevice::init("");

  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(&myCallback);
  pBLEScan->setActiveScan(true);
}

void loop() {
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->start(2, false);
  pBLEScan->clearResults();

  unsigned long now = millis();

  // Remove devices not seen for more than absenceThreshold
  for (auto it = devices.begin(); it != devices.end();) {
    if (now - it->second.lastSeen > absenceThreshold) {
      Serial.print("❌ ");
      Serial.print(it->second.name);
      Serial.println(" left range");
      it = devices.erase(it);
    } else {
      ++it;
    }
  }

  // Print currently present devices every 10 sec
  if (now - lastPrintTime >= printInterval) {
    Serial.println("📋 Devices currently in range:");
    if (devices.empty()) {
      Serial.println("  (none)");
    } else {
      for (auto &entry : devices) {
        Serial.print("  ✅ ");
        Serial.println(entry.second.name);
      }
    }
    Serial.println("-----------------------------");
    lastPrintTime = now;
  }

  delay(2000);
}

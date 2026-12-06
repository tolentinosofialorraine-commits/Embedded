
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

// ---- Configuration ---------------------------------------------------
const int LED_PIN = 19;

// Custom 128-bit UUIDs identifying our service/characteristic.
#define SERVICE_UUID        "0000ffe0-0000-1000-8000-00805f9b34fb"
#define CHARACTERISTIC_UUID "0000ffe1-0000-1000-8000-00805f9b34fb"

// Command fragments RoboRemo may send for each state.
const char* CMD_ON_FRAGMENTS[]  = { "T0:1", "C:1" };
const char* CMD_OFF_FRAGMENTS[] = { "T0:0", "C:0" };

// ---- Helpers -----------------------------------------------------------
bool containsAny(const String &text, const char* fragments[], size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (text.indexOf(fragments[i]) != -1) return true;
  }
  return false;
}

void setLed(bool on) {
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  Serial.println(on ? "LED ON" : "LED OFF");
}

// ---- BLE callback --------------------------------------------------
class SwitchCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    String command = pCharacteristic->getValue();
    if (command.length() == 0) return;

    command.trim();
    command.toUpperCase();

    if (command == "1" || containsAny(command, CMD_ON_FRAGMENTS, 2)) {
      setLed(true);
    } else if (command == "0" || containsAny(command, CMD_OFF_FRAGMENTS, 2)) {
      setLed(false);
    }
  }
};

// ---- Setup / loop ----------------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  BLEDevice::init("ESP32_LED");
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ   |
    BLECharacteristic::PROPERTY_WRITE  |
    BLECharacteristic::PROPERTY_WRITE_NR |
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pCharacteristic->addDescriptor(new BLE2902());
  pCharacteristic->setCallbacks(new SwitchCallbacks());

  pService->start();
  BLEDevice::getAdvertising()->start();
  Serial.println("BLE ready — pair with RoboRemo as ESP32_LED.");
}

void loop() {
  delay(1000); // Nothing to poll; all work happens in the BLE callback.
}

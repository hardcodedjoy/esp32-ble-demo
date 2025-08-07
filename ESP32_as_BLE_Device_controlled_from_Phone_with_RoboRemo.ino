#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>


#define SERVICE_UUID        "12345678-1234-5678-1234-56789abcdef0" // Custom BLE Service
#define CHARACTERISTIC_UUID "12345678-1234-5678-1234-56789abcdef1" // Custom BLE Characteristic

// in RoboRemo settings, leave the Service and Characteristics selection to "auto",
// then CONNECT -> Bluetooth (BLE) -> "ESP32-BLE"

BLECharacteristic * pCharacteristic;
String receivedCommand = "";
bool deviceConnected = false;

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("Client connected");
  }

  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    Serial.println("Client disconnected");
    // Restart advertising after disconnect
    BLEDevice::startAdvertising();
    Serial.println("Advertising restarted");
  }
};

class MyCharacteristicCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String rxValue = pCharacteristic->getValue();

    for (auto c : rxValue) {
      if (c == '\n') {
        // Command completed
        Serial.print("Received: ");
        Serial.println(receivedCommand);

        // Prepare response
        String response = "Received: " + receivedCommand + "\n";

        // Send notification back
        if (deviceConnected) {
          pCharacteristic->setValue(response);
          pCharacteristic->notify();
        }

        // Clear command buffer
        receivedCommand.clear();
      } else {
        receivedCommand += c;
      }
    }
  }
};

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE device");
  BLEDevice::init("ESP32-BLE");

  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  
  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_WRITE |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  pCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

  // Set initial value
  pCharacteristic->setValue("Ready\n");

  pService->start();

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);

  // The connection interval determines how often
  // the central device (e.g., your phone) and the peripheral (ESP32) communicate.

  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMaxPreferred(0x12);

  BLEDevice::startAdvertising();

  Serial.println("Waiting a client connection to notify...");
}

void loop() {
  // Do nothing here; all handling is done via callbacks
  delay(1000);
}

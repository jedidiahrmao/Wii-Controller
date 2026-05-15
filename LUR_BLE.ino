#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <BMI160Gen.h>
#include <Wire.h>

// BLE Global Variables
BLEServer *pServer = NULL;
BLECharacteristic *pTxCharacteristic;
bool deviceConnected = false;
bool oldDeviceConnected = false;

#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// Sensor Global Variables
const int i2c_addr = 0x69;
const int sda_pin = 8; 
const int scl_pin = 9; 
const int buttonPin = 2;
float ax, ay, az;
float roll;

int buttonState = 0; // button state

// Server Callbacks
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) { deviceConnected = true; };
  void onDisconnect(BLEServer *pServer) { deviceConnected = false; }
};

void setup() {
  Serial.begin(115200);

  // 1. BLE Initialization
  BLEDevice::init("ESP32_Motion_Sensor");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY);
  pTxCharacteristic->addDescriptor(new BLE2902());
  pService->start();
  pServer->getAdvertising()->start();

  // 2. BMI160 Initialization
  Wire.begin(sda_pin, scl_pin);
  if (!BMI160.begin(BMI160GenClass::I2C_MODE, i2c_addr)) {
    Serial.println("BMI160 failed!");
    while (1);

  // initialize the pushbutton pin as an input:
  pinMode(buttonPin, INPUT);
  }
}

void loop() {
  if (deviceConnected) {
    // Accelerometer
    int ax_raw, ay_raw, az_raw;
    BMI160.readAccelerometer(ax_raw, ay_raw, az_raw);

    ax = ax_raw / 16384.0;
    ay = ay_raw / 16384.0;
    az = az_raw / 16384.0;
    roll = atan2(-ax, sqrt(ay * ay + az * az)) * 180 / 3.14;

    // Button
    buttonState = digitalRead(buttonPin);

    String status = "OFF";
    if (roll < -30) status = "RIGHT_ON";
    else if (roll > 30) status = "LEFT_ON";

    if (buttonState == HIGH) status = "UP_ON";

    // Update BLE and Notify
    pTxCharacteristic->setValue(status.c_str());
    pTxCharacteristic->notify(); 
    
    Serial.println("Sent BLE Notify: " + status);
  }

  // Handle Reconnection logic
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    pServer->startAdvertising();
    oldDeviceConnected = false;
  }
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = true;
  }

  delay(100); // Adjust frequency as needed
}
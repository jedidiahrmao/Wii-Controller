#include <BLEDevice.h> // library to manage the ESP32 bluetooth hardware
#include <BLEServer.h> // functionality to act as a server
#include <BLEUtils.h> // helper functions for formatting and managing BLE data
#include <BLE2902.h> // for notifications
#include <BMI160Gen.h> // BMI160 accelerometer
#include <Wire.h> // I2C devices

// BLE Global Variables
BLEServer *pServer = NULL; // store the server in a null pointer, for now
BLECharacteristic *pTxCharacteristic; // characteristic is specifically transmit
bool deviceConnected = false; // tracking if the device is connected or not
bool oldDeviceConnected = false; // status of the previous connection

#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E" // randomly generated service unique ID
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" // transmit unique ID

// Sensor Global Variables
const int i2c_addr = 0x69; // BMI160 I2C address
const int sda_pin = 8; // BMI160 SDA
const int scl_pin = 9;  // BMI160 SCL
const int buttonPin = 2; // button pin
float ax, ay, az; // accelerometer data
float gx, gy, gz; // gyroscope data
float pitch, roll, yaw; // angular values
float last_pitch, last_roll, last_yaw; // to calculate change
int flag = 0; // AD flag

unsigned long lastTime = 0; // used to calculate dt for integration

int buttonState = 0; // button state

// Server Callbacks
class MyServerCallbacks : public BLEServerCallbacks { // things that happen on connect or disconnect
  void onConnect(BLEServer *pServer) { deviceConnected = true; }; // makes the flag true when a device is connected
  void onDisconnect(BLEServer *pServer) { deviceConnected = false; } // flag is false when disconnected
};

void setup() {
  Serial.begin(115200); // baud rate

  // 1. BLE Initialization
  BLEDevice::init("ESP32_Motion_Sensor"); // bluetooth name when scanning for devices on the Python lbrary
  pServer = BLEDevice::createServer(); // creates the server object
  pServer->setCallbacks(new MyServerCallbacks()); // assigns connect/disconnect to setCallbacks element in pServer
  BLEService *pService = pServer->createService(SERVICE_UUID); // service created using unique UUID
  pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY); // creates the data channel and sets it to NOTIFY (transmit) mode
  pTxCharacteristic->addDescriptor(new BLE2902()); // allows for laptop to subscribe to transmit characteristic
  pService->start(); // start the BLE service
  pServer->getAdvertising()->start(); // starts advertising the service

  // 2. BMI160 Initialization
  Wire.begin(sda_pin, scl_pin); // defines SDA and SCL for I2C
  if (!BMI160.begin(BMI160GenClass::I2C_MODE, i2c_addr)) { // if BMI is not connected properly, pause code
    Serial.println("BMI160 failed!");
    while (1);
  }
  // initialize the pushbutton pin as an input:
  pinMode(buttonPin, INPUT);
}

void loop() {
  if (deviceConnected) {
    // Accelerometer
    int ax_raw, ay_raw, az_raw; // raw accelerometer values
    BMI160.readAccelerometer(ax_raw, ay_raw, az_raw);

    // Gyroscope
    int gx_raw, gy_raw, gz_raw; // raw gyroscope values
    BMI160.readGyro(gx_raw, gy_raw, gz_raw); 

    // calculate actual elapsed time (dt)
    unsigned long currentTime = millis();
    float dt = (currentTime - lastTime) / 1000.0; // Convert milliseconds to seconds
    lastTime = currentTime;

    // calculate real values
    ax = ax_raw / 16384.0;
    ay = ay_raw / 16384.0;
    az = az_raw / 16384.0;

    gx = gx_raw / 16.4 * 3.14 / 180.0;
    gy = gy_raw / 16.4 * 3.14 / 180.0;
    gz = gz_raw / 16.4 * 3.14 / 180.0;

    // Calculate pitch and roll from accelerometer data
    pitch = atan2(ay, sqrt(ax * ax + az * az)) * 180 / 3.14;
    roll = atan2(-ax, az) * 180 / 3.14;

    // Integrate gyroscope data to get yaw
    yaw += gz * dt * 180 / 3.14;

    // Button
    buttonState = digitalRead(buttonPin);

    // see pitch value and change in yaw
    if (pitch < 30 && (yaw - last_yaw) > 150) { // if tilted left, flag increases by 1
      flag = flag + 1;
    }
    if (pitch < 30 && (yaw - last_yaw) < -150) { // if tilted right, flag decreases by 1
      flag = flag - 1;
    }

    if (flag > 1) flag = 1; // a "double tilt" is corrected to be just one
    if (flag < -1) flag = -1; 

    if (-95 < pitch && pitch < -70) flag = 0; // setting the upright position to be off

    String status = "OFF"; // by default, off

    // decision for status
    if (-30 < pitch && pitch < 30 && -10 < roll && roll < 30) {
      status = "S_ON";
    } else if (flag > 0) {
      status = "A_ON ";
    } else if (flag < 0) {
      status = "D_ON ";
    } else {
      status = "OFF";
    }

    // assigning last pitch, roll, yaw
    last_pitch = pitch;
    last_roll = roll;
    last_yaw = yaw;

    if (buttonState == HIGH) status = "JUMP_ON"; // press w

    // Update BLE and Notify
    pTxCharacteristic->setValue(status.c_str()); // transmit status into buffer
    pTxCharacteristic->notify();  // notify that something will be sent
    
    // Serial.println("Sent BLE Notify: " + status); // testing code
  }

  // Handle Reconnection logic
  if (!deviceConnected && oldDeviceConnected) { // if NOT connected AND WAS connected, start advertising
    delay(500);
    pServer->startAdvertising();
    oldDeviceConnected = false;
  }
  if (deviceConnected && !oldDeviceConnected) { // set "WAS" connected variable to True if the device is connected and the previous status is False 
    oldDeviceConnected = true;
  }

  delay(100); // delay 0.1 s
}
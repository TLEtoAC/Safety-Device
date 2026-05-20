#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <HardwareSerial.h>

// SIM800C Setup
#define RX_PIN 16
#define TX_PIN 17
HardwareSerial sim800(1);

// ADXL345 Setup
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
#define MOVEMENT_THRESHOLD 5.0

bool accelAvailable = false;  // ✅ NEW FLAG

// Emergency Contact
#define PHONE_NUMBER "+917020216776"

// Button Setup
#define BUTTON_PIN 4

// Previous acceleration values
float prevX = 0, prevY = 0, prevZ = 0;

void setup() {
    Serial.begin(115200);
    Wire.begin();
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    sim800.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
    delay(2000);

    Serial.println("✅ Device Ready! Press Button to Activate SOS");

    // ✅ Graceful ADXL Handling
    if (!accel.begin()) {
        Serial.println("⚠ WARNING: ADXL345 not detected! Movement detection disabled.");
        accelAvailable = false;
    } else {
        Serial.println("✅ ADXL345 detected.");
        accelAvailable = true;
    }

    checkSIMStatus();
}

void loop() {
    if (accelAvailable) {
        detectMovement();
    } else {
        tryReconnectAccel();  // ✅ Retry connection
    }

    checkButtonPress();  // Always active
}

// 🔁 Retry ADXL connection
void tryReconnectAccel() {
    static unsigned long lastAttempt = 0;

    if (millis() - lastAttempt > 5000) {  // retry every 5 sec
        Serial.println("🔄 Retrying ADXL345 connection...");
        if (accel.begin()) {
            Serial.println("✅ ADXL345 reconnected!");
            accelAvailable = true;
        }
        lastAttempt = millis();
    }
}

// Movement detection
void detectMovement() {
    sensors_event_t event;
    accel.getEvent(&event);

    float currX = event.acceleration.x;
    float currY = event.acceleration.y;
    float currZ = event.acceleration.z;

    float deltaX = abs(currX - prevX);
    float deltaY = abs(currY - prevY);
    float deltaZ = abs(currZ - prevZ);

    if (deltaX > MOVEMENT_THRESHOLD || deltaY > MOVEMENT_THRESHOLD || deltaZ > MOVEMENT_THRESHOLD) {
        Serial.println("⚠ ALERT: Sudden Movement Detected! ⚠");
        triggerEmergency();
    }

    prevX = currX;
    prevY = currY;
    prevZ = currZ;

    delay(500);
}

// Button press
void checkButtonPress() {
    if (digitalRead(BUTTON_PIN) == LOW) {
        Serial.println("🚨 SOS Button Pressed! Sending Alert...");
        triggerEmergency();
        delay(3000);
    }
}

// Emergency trigger
void triggerEmergency() {
    sendSMS();
    delay(3000);
    makeCall();
}

// Send AT command
void sendATCommand(String command, int waitTime = 1000) {
    Serial.println("📡 Sending: " + command);

    while (sim800.available()) sim800.read();

    sim800.println(command);
    delay(waitTime);

    while (sim800.available()) {
        Serial.write(sim800.read());
    }
}

// SIM status
void checkSIMStatus() {
    Serial.println("🔄 Checking SIM800C Network...");

    sendATCommand("AT", 1000);
    sendATCommand("AT+CSQ", 1000);
    sendATCommand("AT+CREG?", 1000);
    sendATCommand("AT+CFUN?", 1000);

    Serial.println("✅ SIM800C is Ready.");
}

// Send SMS
void sendSMS() {
    Serial.println("📩 Sending SMS...");
    sendATCommand("AT+CMGF=1", 1000);
    sendATCommand("AT+CMGS=\"" PHONE_NUMBER "\"", 1000);

    sim800.println("🚨 Emergency! SOS triggered.");
    delay(500);
    sim800.write(26);

    Serial.println("✅ SMS Sent!");
}

// Make Call
void makeCall() {
    Serial.println("📞 Calling " PHONE_NUMBER "...");

    sendATCommand("AT+CLCC", 1000);
    sendATCommand("AT+COLP=1", 1000);
    sendATCommand("ATD" PHONE_NUMBER ";", 1000);

    Serial.println("⏳ Waiting for call to connect...");
    delay(20000);

    Serial.println("🔴 Ending Call...");
    sendATCommand("ATH", 1000);
}
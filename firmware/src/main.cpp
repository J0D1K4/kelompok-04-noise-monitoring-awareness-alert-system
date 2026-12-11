#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("================================");
    Serial.println("NOISE MONITORING SYSTEM");
    Serial.println("ESP32-S3 INITIALIZATION OK");
    Serial.println("================================");
}

void loop() {
    Serial.println("System is running...");
    delay(1000);
}

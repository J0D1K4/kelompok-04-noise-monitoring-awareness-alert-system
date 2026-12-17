#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"

#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

// MQTT
WiFiClient espClient;
PubSubClient mqttClient(espClient);

const char *MQTT_TOPIC_MONITOR = "noise/monitor";
const char *MQTT_TOPIC_CONTROL = "noise/control";

// LCD I2C
hd44780_I2Cexp lcd;
bool lcdReady = false;

// Pin
#define MIC_PIN       34
#define LED_RED       25
#define LED_YELLOW    26
#define LED_GREEN     27
#define BUZZER_PIN    32
#define BUTTON_PIN    33

#define SDA_PIN       21
#define SCL_PIN       22

// Threshold LOW, MEDIUM, HIGH
const int thresholds[] = {30, 20, 10};

const int SAMPLE_COUNT = 40;
const int WARNING_RATIO = 60;

const TickType_t SENSOR_INTERVAL = pdMS_TO_TICKS(50);
const TickType_t DISPLAY_INTERVAL = pdMS_TO_TICKS(200);

// Status kebisingan
enum NoiseStatus {
    NORMAL,
    WARNING,
    ALERT
};

// Data antar-task
struct SensorData {
    int noiseLevel;
};

struct DisplayData {
    int noiseLevel;
    int sensitivity;
    NoiseStatus status;
};

struct MQTTData {
    int noiseLevel;
    int sensitivity;
    NoiseStatus status;
    bool buzzerEnabled;
};

// Queue
QueueHandle_t sensorQueue;
QueueHandle_t displayQueue;
QueueHandle_t sensitivityQueue;
QueueHandle_t buttonSyncQueue;
QueueHandle_t buzzerQueue;
QueueHandle_t mqttDataQueue;

const char *sensitivityName[] = {
    "", "LOW", "MEDIUM", "HIGH"
};

// Mengatur LED
void updateLED(NoiseStatus status) {
    digitalWrite(LED_GREEN, status == NORMAL);
    digitalWrite(LED_YELLOW, status == WARNING);
    digitalWrite(LED_RED, status == ALERT);
}

// Menampilkan data LCD
void updateLCD(DisplayData data) {
    char line1[17] = "";
    char line2[17] = "";

    snprintf(
        line1,
        sizeof(line1),
        "L:%d S:%s",
        data.noiseLevel,
        sensitivityName[data.sensitivity]
    );

    switch (data.status) {
        case NORMAL:
            snprintf(line2, sizeof(line2), "STATUS: NORMAL");
            break;

        case WARNING:
            snprintf(line2, sizeof(line2), "STATUS: WARNING");
            break;

        case ALERT:
            snprintf(line2, sizeof(line2), "STATUS: ALERT!");
            break;
    }

    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.print("                ");

    lcd.setCursor(0, 1);
    lcd.print(line2);
    lcd.print("                ");
}

// Menghubungkan ESP32 ke Wi-Fi
void connectWiFi() {
    Serial.println("Connecting to Wi-Fi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;

    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.println("Wi-Fi Connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    }
    else {
        Serial.println();
        Serial.println("Wi-Fi connection failed!");
    }
}

// Menerima perintah dari MQTTX
void mqttCallback(char *topic, byte *payload, unsigned int length) {
    if (strcmp(topic, MQTT_TOPIC_CONTROL) != 0) {
        return;
    }

    JsonDocument doc;

    DeserializationError error = deserializeJson(
        doc,
        payload,
        length
    );

    if (error) {
        Serial.println("Invalid MQTT command!");
        return;
    }

    const char *command = doc["command"] | "";

    if (strcmp(command, "sensitivity") == 0) {
        const char *value = doc["value"] | "";

        int newSensitivity = 0;

        if (strcmp(value, "LOW") == 0) {
            newSensitivity = 1;
        }
        else if (strcmp(value, "MEDIUM") == 0) {
            newSensitivity = 2;
        }
        else if (strcmp(value, "HIGH") == 0) {
            newSensitivity = 3;
        }

        if (newSensitivity >= 1 && newSensitivity <= 3) {
            xQueueOverwrite(sensitivityQueue, &newSensitivity);
            xQueueOverwrite(buttonSyncQueue, &newSensitivity);

            Serial.print("MQTT Sensitivity: ");
            Serial.println(sensitivityName[newSensitivity]);
        }
    }
    else if (strcmp(command, "buzzer") == 0) {
        if (doc["value"].is<bool>()) {
            bool enabled = doc["value"].as<bool>();

            xQueueOverwrite(buzzerQueue, &enabled);

            Serial.print("MQTT Buzzer: ");
            Serial.println(enabled ? "ON" : "OFF");
        }
    }
}

// TASK 1: Membaca sensor
void sensorTask(void *parameter) {
    SensorData data;

    while (true) {
        int minimum = 4095;
        int maximum = 0;

        for (int i = 0; i < SAMPLE_COUNT; i++) {
            int value = analogRead(MIC_PIN);

            if (value < minimum) minimum = value;
            if (value > maximum) maximum = value;

            vTaskDelay(pdMS_TO_TICKS(1));
        }

        data.noiseLevel = maximum - minimum;
        xQueueOverwrite(sensorQueue, &data);

        vTaskDelay(SENSOR_INTERVAL);
    }
}

// TASK 2: Memproses data dan mengendalikan output
void processingTask(void *parameter) {
    SensorData sensorData;
    DisplayData displayData;

    NoiseStatus currentStatus = NORMAL;
    int currentSensitivity = 2;

    bool buzzerEnabled = true;
    bool buzzerState = false;

    uint32_t nextBeep = 0;
    uint32_t buzzerOffTime = 0;

    while (true) {
        int newSensitivity;
        bool newBuzzerState;

        if (xQueueReceive(sensitivityQueue, &newSensitivity, 0) == pdPASS) {
            if (newSensitivity >= 1 && newSensitivity <= 3) {
                currentSensitivity = newSensitivity;
            }
        }

        if (xQueueReceive(buzzerQueue, &newBuzzerState, 0) == pdPASS) {
            buzzerEnabled = newBuzzerState;

            if (!buzzerEnabled) {
                digitalWrite(BUZZER_PIN, LOW);
                buzzerState = false;
            }
        }

        if (xQueueReceive(sensorQueue, &sensorData, pdMS_TO_TICKS(10)) == pdPASS) {
            int level = sensorData.noiseLevel;

            int alertThreshold = thresholds[currentSensitivity - 1];
            int warningThreshold = alertThreshold * WARNING_RATIO / 100;

            // FSM tanpa histerisis
            if (level >= alertThreshold) {
                currentStatus = ALERT;
            }
            else if (level >= warningThreshold) {
                currentStatus = WARNING;
            }
            else {
                currentStatus = NORMAL;
            }

            updateLED(currentStatus);

            displayData.noiseLevel = level;
            displayData.sensitivity = currentSensitivity;
            displayData.status = currentStatus;

            xQueueOverwrite(displayQueue, &displayData);

            // Data untuk MQTT
            MQTTData mqttData;

            mqttData.noiseLevel = level;
            mqttData.sensitivity = currentSensitivity;
            mqttData.status = currentStatus;
            mqttData.buzzerEnabled = buzzerEnabled;

            xQueueOverwrite(mqttDataQueue, &mqttData);

            // Serial Monitor
            Serial.print("Noise Level: ");
            Serial.print(level);
            Serial.print(" | Status: ");

            switch (currentStatus) {
                case NORMAL:
                    Serial.print("NORMAL");
                    break;

                case WARNING:
                    Serial.print("WARNING");
                    break;

                case ALERT:
                    Serial.print("ALERT");
                    break;
            }

            Serial.print(" | Sensitivity: ");
            Serial.println(sensitivityName[currentSensitivity]);
        }

        // Buzzer non-blocking
        uint32_t now = millis();

        if (buzzerEnabled && currentStatus == ALERT) {
            if (!buzzerState && (int32_t)(now - nextBeep) >= 0) {
                digitalWrite(BUZZER_PIN, HIGH);

                buzzerState = true;
                buzzerOffTime = now + 150;
                nextBeep = now + 1000;
            }

            if (buzzerState && (int32_t)(now - buzzerOffTime) >= 0) {
                digitalWrite(BUZZER_PIN, LOW);
                buzzerState = false;
            }
        }
        else {
            digitalWrite(BUZZER_PIN, LOW);
            buzzerState = false;
            nextBeep = now;
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

// TASK 3: LCD
void displayTask(void *parameter) {
    DisplayData data = {0, 2, NORMAL};

    while (true) {
        if (xQueueReceive(displayQueue, &data, DISPLAY_INTERVAL) == pdPASS) {
            if (lcdReady) {
                updateLCD(data);
            }
        }
    }
}

// TASK 4: Push button
void buttonTask(void *parameter) {
    bool lastReading = HIGH;
    bool stableState = HIGH;

    uint32_t lastDebounceTime = 0;
    int buttonSensitivity = 2;

    while (true) {
        // Sinkronisasi jika sensitivitas diubah melalui MQTT
        int syncedSensitivity;

        if (xQueueReceive(buttonSyncQueue, &syncedSensitivity, 0) == pdPASS) {
            buttonSensitivity = syncedSensitivity;
        }

        bool reading = digitalRead(BUTTON_PIN);

        if (reading != lastReading) {
            lastDebounceTime = millis();
            lastReading = reading;
        }

        if (millis() - lastDebounceTime >= 50) {
            if (reading != stableState) {
                stableState = reading;

                if (stableState == LOW) {
                    buttonSensitivity++;

                    if (buttonSensitivity > 3) {
                        buttonSensitivity = 1;
                    }

                    xQueueOverwrite(
                        sensitivityQueue,
                        &buttonSensitivity
                    );

                    Serial.print("Sensitivity: ");
                    Serial.println(sensitivityName[buttonSensitivity]);
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// TASK 5: MQTT
void mqttTask(void *parameter) {
    MQTTData mqttData = {0, 2, NORMAL, true};

    uint32_t lastPublishTime = 0;
    uint32_t lastWiFiAttempt = 0;

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setKeepAlive(30);
    mqttClient.setSocketTimeout(5);

    while (true) {
        // Memeriksa koneksi Wi-Fi
        if (WiFi.status() != WL_CONNECTED) {
            if (millis() - lastWiFiAttempt >= 10000) {
                lastWiFiAttempt = millis();

                Serial.println("Reconnecting Wi-Fi...");
                WiFi.reconnect();
            }

            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // Menghubungkan ke MQTT broker
        if (!mqttClient.connected()) {
            String clientId = "NoiseMonitor-" + WiFi.macAddress();
            clientId.replace(":", "");

            Serial.println("Connecting to MQTT broker...");

            if (mqttClient.connect(clientId.c_str())) {
                Serial.println("MQTT Connected!");

                mqttClient.subscribe(MQTT_TOPIC_CONTROL);
                Serial.println("Subscribed to noise/control");
            }
            else {
                Serial.print("MQTT connection failed, state: ");
                Serial.println(mqttClient.state());

                vTaskDelay(pdMS_TO_TICKS(3000));
                continue;
            }
        }

        mqttClient.loop();

        // Mengirim data monitoring setiap 1 detik
        if (millis() - lastPublishTime >= 1000) {
            lastPublishTime = millis();

            if (xQueuePeek(mqttDataQueue, &mqttData, 0) == pdPASS) {
                JsonDocument doc;

                doc["noise_level"] = mqttData.noiseLevel;
                doc["status"] =
                    mqttData.status == NORMAL ? "NORMAL" :
                    mqttData.status == WARNING ? "WARNING" : "ALERT";

                doc["sensitivity"] = sensitivityName[mqttData.sensitivity];
                doc["buzzer_enabled"] = mqttData.buzzerEnabled;

                char message[200];
                serializeJson(doc, message, sizeof(message));

                mqttClient.publish(MQTT_TOPIC_MONITOR, message);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// SETUP
void setup() {
    Serial.begin(115200);
    Serial.println("NOISE MONITORING SYSTEM");

    pinMode(MIC_PIN, INPUT);

    pinMode(LED_RED, OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);

    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    analogReadResolution(12);

    updateLED(NORMAL);
    digitalWrite(BUZZER_PIN, LOW);

    // Koneksi Wi-Fi
    connectWiFi();

    // I2C dan LCD
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);

    int lcdStatus = lcd.begin(16, 2);

    if (lcdStatus == 0) {
        lcdReady = true;

        lcd.backlight();
        lcd.clear();

        lcd.setCursor(0, 0);
        lcd.print("NOISE MONITOR");

        lcd.setCursor(0, 1);
        lcd.print("SYSTEM READY");
    }
    else {
        Serial.println("LCD initialization failed!");
    }

    // Queue
    sensorQueue = xQueueCreate(1, sizeof(SensorData));
    displayQueue = xQueueCreate(1, sizeof(DisplayData));
    sensitivityQueue = xQueueCreate(1, sizeof(int));
    buttonSyncQueue = xQueueCreate(1, sizeof(int));
    buzzerQueue = xQueueCreate(1, sizeof(bool));
    mqttDataQueue = xQueueCreate(1, sizeof(MQTTData));

    if (sensorQueue == NULL ||
        displayQueue == NULL ||
        sensitivityQueue == NULL ||
        buttonSyncQueue == NULL ||
        buzzerQueue == NULL ||
        mqttDataQueue == NULL) {

        Serial.println("Queue creation failed!");

        while (true) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    // Sensitivitas awal MEDIUM
    int initialSensitivity = 2;
    xQueueOverwrite(sensitivityQueue, &initialSensitivity);

    DisplayData initialDisplayData = {0, 2, NORMAL};
    xQueueOverwrite(displayQueue, &initialDisplayData);

    MQTTData initialMQTTData = {0, 2, NORMAL, true};
    xQueueOverwrite(mqttDataQueue, &initialMQTTData);

    // FreeRTOS tasks
    BaseType_t taskSensor = xTaskCreate(
        sensorTask, "Sensor Task", 4096, NULL, 3, NULL
    );

    BaseType_t taskProcessing = xTaskCreate(
        processingTask, "Processing Task", 4096, NULL, 2, NULL
    );

    BaseType_t taskDisplay = xTaskCreate(
        displayTask, "Display Task", 4096, NULL, 1, NULL
    );

    BaseType_t taskButton = xTaskCreate(
        buttonTask, "Button Task", 2048, NULL, 2, NULL
    );

    BaseType_t taskMQTT = xTaskCreate(
        mqttTask, "MQTT Task", 6144, NULL, 1, NULL
    );

    if (taskSensor != pdPASS ||
        taskProcessing != pdPASS ||
        taskDisplay != pdPASS ||
        taskButton != pdPASS ||
        taskMQTT != pdPASS) {

        Serial.println("Task creation failed!");

        while (true) {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    Serial.println("All tasks started");
    Serial.println("System ready");
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}
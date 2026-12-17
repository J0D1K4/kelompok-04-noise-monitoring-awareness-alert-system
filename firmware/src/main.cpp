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

// LCD
hd44780_I2Cexp lcd;
bool lcdReady = false;

// Pin ESP32
#define MIC_PIN       34
#define LED_RED       25
#define LED_YELLOW    26
#define LED_GREEN     27
#define BUZZER_PIN    32
#define BUTTON_PIN    33
#define SDA_PIN       21
#define SCL_PIN       22

// Parameter sensor dan sistem
const int thresholds[] = {30, 20, 10}; // LOW, MEDIUM, HIGH
const int SAMPLE_COUNT = 40;
const int WARNING_RATIO = 60;
const TickType_t SENSOR_INTERVAL = pdMS_TO_TICKS(50);
const TickType_t DISPLAY_INTERVAL = pdMS_TO_TICKS(200);

enum NoiseStatus { NORMAL, WARNING, ALERT };

// Data kondisi sistem yang digunakan oleh LCD dan MQTT
struct SystemData {
    int noiseLevel;
    int sensitivity;
    NoiseStatus status;
    bool buzzerEnabled;
};

// Queue komunikasi antartask
QueueHandle_t sensorQueue;
QueueHandle_t displayQueue;
QueueHandle_t sensitivityQueue;
QueueHandle_t buttonSyncQueue;
QueueHandle_t buzzerQueue;
QueueHandle_t mqttDataQueue;

const char *sensitivityName[] = {"", "LOW", "MEDIUM", "HIGH"};

// Mengubah status menjadi teks
const char *statusName(NoiseStatus status) {
    switch (status) {
        case WARNING: return "WARNING";
        case ALERT:   return "ALERT";
        default:      return "NORMAL";
    }
}

// Mengubah teks sensitivitas MQTT menjadi indeks 1-3
int sensitivityIndex(const char *value) {
    if (strcmp(value, "LOW") == 0) return 1;
    if (strcmp(value, "MEDIUM") == 0) return 2;
    if (strcmp(value, "HIGH") == 0) return 3;
    return 0;
}

void updateLED(NoiseStatus status) {
    digitalWrite(LED_GREEN, status == NORMAL);
    digitalWrite(LED_YELLOW, status == WARNING);
    digitalWrite(LED_RED, status == ALERT);
}

void updateLCD(const SystemData &data) {
    char line1[17];
    char line2[17];

    snprintf(line1, sizeof(line1), "L:%d S:%s",
             data.noiseLevel, sensitivityName[data.sensitivity]);
    snprintf(line2, sizeof(line2), "STATUS: %s%s",
             statusName(data.status), data.status == ALERT ? "!" : "");

    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
    lcd.print(line2);
    lcd.print("                ");
}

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
        Serial.println("\nWi-Fi Connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWi-Fi connection failed!");
    }
}

// Menerima perintah dari MQTTX
void mqttCallback(char *topic, byte *payload, unsigned int length) {
    if (strcmp(topic, MQTT_TOPIC_CONTROL) != 0) return;

    JsonDocument doc;
    if (deserializeJson(doc, payload, length)) {
        Serial.println("Invalid MQTT command!");
        return;
    }

    const char *command = doc["command"] | "";

    if (strcmp(command, "sensitivity") == 0) {
        int value = sensitivityIndex(doc["value"] | "");
        if (value != 0) {
            xQueueOverwrite(sensitivityQueue, &value);
            xQueueOverwrite(buttonSyncQueue, &value);
            Serial.print("MQTT Sensitivity: ");
            Serial.println(sensitivityName[value]);
        }
    } else if (strcmp(command, "buzzer") == 0 && doc["value"].is<bool>()) {
        bool enabled = doc["value"].as<bool>();
        xQueueOverwrite(buzzerQueue, &enabled);
        Serial.print("MQTT Buzzer: ");
        Serial.println(enabled ? "ON" : "OFF");
    }
}

// TASK 1: Membaca sensor dan menghitung nilai peak-to-peak
void sensorTask(void *parameter) {
    int noiseLevel;

    while (true) {
        int minimum = 4095;
        int maximum = 0;

        for (int i = 0; i < SAMPLE_COUNT; i++) {
            int value = analogRead(MIC_PIN);
            minimum = min(minimum, value);
            maximum = max(maximum, value);
            vTaskDelay(pdMS_TO_TICKS(1));
        }

        noiseLevel = maximum - minimum;
        xQueueOverwrite(sensorQueue, &noiseLevel);
        vTaskDelay(SENSOR_INTERVAL);
    }
}

// TASK 2: FSM, LED, buzzer, dan pengiriman data ke task lain
void processingTask(void *parameter) {
    SystemData data;
    NoiseStatus currentStatus = NORMAL;
    int currentSensitivity = 2;
    bool buzzerEnabled = true;
    bool buzzerState = false;
    uint32_t nextBeep = 0;
    uint32_t buzzerOffTime = 0;

    while (true) {
        int newSensitivity;
        bool newBuzzerState;

        if (xQueueReceive(sensitivityQueue, &newSensitivity, 0) == pdPASS &&
            newSensitivity >= 1 && newSensitivity <= 3) {
            currentSensitivity = newSensitivity;
        }

        if (xQueueReceive(buzzerQueue, &newBuzzerState, 0) == pdPASS) {
            buzzerEnabled = newBuzzerState;
            if (!buzzerEnabled) {
                digitalWrite(BUZZER_PIN, LOW);
                buzzerState = false;
            }
        }

        int level;
        if (xQueueReceive(sensorQueue, &level, pdMS_TO_TICKS(10)) == pdPASS) {
            int alertThreshold = thresholds[currentSensitivity - 1];
            int warningThreshold = alertThreshold * WARNING_RATIO / 100;

            // FSM: NORMAL -> WARNING -> ALERT sesuai ambang pembacaan
            if (level >= alertThreshold) currentStatus = ALERT;
            else if (level >= warningThreshold) currentStatus = WARNING;
            else currentStatus = NORMAL;

            updateLED(currentStatus);

            data = {level, currentSensitivity, currentStatus, buzzerEnabled};
            xQueueOverwrite(displayQueue, &data);
            xQueueOverwrite(mqttDataQueue, &data);

            Serial.printf("Noise Level: %d | Status: %s | Sensitivity: %s\n",
                          level, statusName(currentStatus), sensitivityName[currentSensitivity]);
        }

        // Buzzer non-blocking: ON 150 ms, berulang setiap 1000 ms saat ALERT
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
        } else {
            digitalWrite(BUZZER_PIN, LOW);
            buzzerState = false;
            nextBeep = now;
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

// TASK 3: Memperbarui LCD
void displayTask(void *parameter) {
    SystemData data = {0, 2, NORMAL, true};

    while (true) {
        if (xQueueReceive(displayQueue, &data, DISPLAY_INTERVAL) == pdPASS && lcdReady) {
            updateLCD(data);
        }
    }
}

// TASK 4: Membaca push button dan mengubah sensitivitas
void buttonTask(void *parameter) {
    bool lastReading = HIGH;
    bool stableState = HIGH;
    uint32_t lastDebounceTime = 0;
    int buttonSensitivity = 2;

    while (true) {
        int syncedSensitivity;
        if (xQueueReceive(buttonSyncQueue, &syncedSensitivity, 0) == pdPASS) {
            buttonSensitivity = syncedSensitivity;
        }

        bool reading = digitalRead(BUTTON_PIN);
        if (reading != lastReading) {
            lastDebounceTime = millis();
            lastReading = reading;
        }

        if (millis() - lastDebounceTime >= 50 && reading != stableState) {
            stableState = reading;
            if (stableState == LOW) {
                buttonSensitivity = buttonSensitivity % 3 + 1;
                xQueueOverwrite(sensitivityQueue, &buttonSensitivity);
                Serial.print("Sensitivity: ");
                Serial.println(sensitivityName[buttonSensitivity]);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// TASK 5: Mengelola koneksi Wi-Fi, MQTT, publish, dan subscribe
void mqttTask(void *parameter) {
    SystemData data = {0, 2, NORMAL, true};
    uint32_t lastPublishTime = 0;
    uint32_t lastWiFiAttempt = 0;

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setKeepAlive(30);
    mqttClient.setSocketTimeout(5);

    while (true) {
        if (WiFi.status() != WL_CONNECTED) {
            if (millis() - lastWiFiAttempt >= 10000) {
                lastWiFiAttempt = millis();
                Serial.println("Reconnecting Wi-Fi...");
                WiFi.reconnect();
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        if (!mqttClient.connected()) {
            String clientId = "NoiseMonitor-" + WiFi.macAddress();
            clientId.replace(":", "");
            Serial.println("Connecting to MQTT broker...");

            if (mqttClient.connect(clientId.c_str())) {
                Serial.println("MQTT Connected!");
                mqttClient.subscribe(MQTT_TOPIC_CONTROL);
                Serial.println("Subscribed to noise/control");
            } else {
                Serial.print("MQTT connection failed, state: ");
                Serial.println(mqttClient.state());
                vTaskDelay(pdMS_TO_TICKS(3000));
                continue;
            }
        }

        mqttClient.loop();

        if (millis() - lastPublishTime >= 1000) {
            lastPublishTime = millis();
            if (xQueuePeek(mqttDataQueue, &data, 0) == pdPASS) {
                JsonDocument doc;
                doc["noise_level"] = data.noiseLevel;
                doc["status"] = statusName(data.status);
                doc["sensitivity"] = sensitivityName[data.sensitivity];
                doc["buzzer_enabled"] = data.buzzerEnabled;

                char message[200];
                serializeJson(doc, message, sizeof(message));
                mqttClient.publish(MQTT_TOPIC_MONITOR, message);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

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
    connectWiFi();

    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);
    if (lcd.begin(16, 2) == 0) {
        lcdReady = true;
        lcd.backlight();
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("NOISE MONITOR");
        lcd.setCursor(0, 1);
        lcd.print("SYSTEM READY");
    } else {
        Serial.println("LCD initialization failed!");
    }

    // Semua queue memakai panjang 1 karena sistem hanya membutuhkan data terbaru
    sensorQueue = xQueueCreate(1, sizeof(int));
    displayQueue = xQueueCreate(1, sizeof(SystemData));
    sensitivityQueue = xQueueCreate(1, sizeof(int));
    buttonSyncQueue = xQueueCreate(1, sizeof(int));
    buzzerQueue = xQueueCreate(1, sizeof(bool));
    mqttDataQueue = xQueueCreate(1, sizeof(SystemData));

    if (!sensorQueue || !displayQueue || !sensitivityQueue ||
        !buttonSyncQueue || !buzzerQueue || !mqttDataQueue) {
        Serial.println("Queue creation failed!");
        while (true) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    int initialSensitivity = 2;
    xQueueOverwrite(sensitivityQueue, &initialSensitivity);

    SystemData initialData = {0, 2, NORMAL, true};
    xQueueOverwrite(displayQueue, &initialData);
    xQueueOverwrite(mqttDataQueue, &initialData);

    // Lima task FreeRTOS dipertahankan sesuai rancangan sistem
    BaseType_t taskSensor = xTaskCreate(sensorTask, "Sensor Task", 4096, NULL, 3, NULL);
    BaseType_t taskProcessing = xTaskCreate(processingTask, "Processing Task", 4096, NULL, 2, NULL);
    BaseType_t taskDisplay = xTaskCreate(displayTask, "Display Task", 4096, NULL, 1, NULL);
    BaseType_t taskButton = xTaskCreate(buttonTask, "Button Task", 2048, NULL, 2, NULL);
    BaseType_t taskMQTT = xTaskCreate(mqttTask, "MQTT Task", 6144, NULL, 1, NULL);

    if (taskSensor != pdPASS || taskProcessing != pdPASS || taskDisplay != pdPASS ||
        taskButton != pdPASS || taskMQTT != pdPASS) {
        Serial.println("Task creation failed!");
        while (true) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    Serial.println("All tasks started");
    Serial.println("System ready");
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}
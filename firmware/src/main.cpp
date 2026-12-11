#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED SSD1306
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(
    U8G2_R0,
    U8X8_PIN_NONE,
    9,
    8
);

// Pin
#define MIC_PIN       4
#define LED_RED       10
#define LED_YELLOW    11
#define LED_GREEN     12
#define BUZZER_PIN    15
#define BUTTON_PIN    16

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

// Queue
QueueHandle_t sensorQueue;
QueueHandle_t displayQueue;
QueueHandle_t sensitivityQueue;

const char *sensitivityName[] = {
    "", "LOW", "MEDIUM", "HIGH"
};

// Mengatur LED
void updateLED(NoiseStatus status) {
    digitalWrite(LED_GREEN, status == NORMAL);
    digitalWrite(LED_YELLOW, status == WARNING);
    digitalWrite(LED_RED, status == ALERT);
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

    bool buzzerState = false;
    uint32_t nextBeep = 0;
    uint32_t buzzerOffTime = 0;

    while (true) {
        int newSensitivity;

        if (xQueueReceive(sensitivityQueue, &newSensitivity, 0) == pdPASS) {
            if (newSensitivity >= 1 && newSensitivity <= 3) {
                currentSensitivity = newSensitivity;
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

        if (currentStatus == ALERT) {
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
    }
}

// TASK 3: OLED
void displayTask(void *parameter) {
    DisplayData data = {0, 2, NORMAL};

    char noiseText[24];
    char sensitivityText[24];

    Serial.println("Display Task Started");

    // Inisialisasi OLED
    display.begin();
    display.setPowerSave(0);
    display.setContrast(255);

    // Pengujian tampilan awal, mengikuti OLED recovery test
    for (int i = 0; i < 5; i++) {
        display.setPowerSave(0);
        display.clearBuffer();
        display.drawFrame(0, 0, 128, 64);
        display.setFont(u8g2_font_6x12_tf);

        display.drawStr(8, 16, "NOISE MONITOR");
        display.drawStr(8, 32, "OLED RECOVERY");
        display.drawStr(8, 48, "SYSTEM READY");

        display.sendBuffer();

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    Serial.println("OLED startup display completed");

    while (true) {
        xQueueReceive(displayQueue, &data, DISPLAY_INTERVAL);

        display.setPowerSave(0);
        display.clearBuffer();
        display.drawFrame(0, 0, 128, 64);
        display.setFont(u8g2_font_6x12_tf);

        display.drawStr(8, 13, "NOISE MONITOR");

        snprintf(
            noiseText,
            sizeof(noiseText),
            "Level: %d",
            data.noiseLevel
        );
        display.drawStr(8, 28, noiseText);

        display.drawStr(8, 42, "Status:");

        switch (data.status) {
            case NORMAL:
                display.drawStr(55, 42, "NORMAL");
                break;
            case WARNING:
                display.drawStr(55, 42, "WARNING");
                break;
            case ALERT:
                display.drawStr(55, 42, "ALERT!");
                break;
        }

        snprintf(
            sensitivityText,
            sizeof(sensitivityText),
            "Sensitivity: %s",
            sensitivityName[data.sensitivity]
        );

        display.drawStr(8, 57, sensitivityText);
        display.sendBuffer();
    }
}

// TASK 4: Push button
void buttonTask(void *parameter) {
    bool lastReading = HIGH;
    bool stableState = HIGH;

    uint32_t lastDebounceTime = 0;
    int buttonSensitivity = 2;

    while (true) {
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

    // I2C
    Wire.begin(8, 9);
    Wire.setClock(100000);
    delay(500);

    // Queue
    sensorQueue = xQueueCreate(1, sizeof(SensorData));
    displayQueue = xQueueCreate(1, sizeof(DisplayData));
    sensitivityQueue = xQueueCreate(1, sizeof(int));

    if (sensorQueue == NULL ||
        displayQueue == NULL ||
        sensitivityQueue == NULL) {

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

    if (taskSensor != pdPASS ||
        taskProcessing != pdPASS ||
        taskDisplay != pdPASS ||
        taskButton != pdPASS) {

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
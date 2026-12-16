#include <Arduino.h>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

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
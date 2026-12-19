#include <Arduino.h>
#include "esp_sleep.h"
#include "esp_timer.h"
#define TRIG_PIN        26
#define ECHO_PIN        25
#define USE_POWER_GATE  0
#define SENSOR_PWR_PIN  27
#define SAMPLE_COUNT        5                       
#define LIGHT_SLEEP_US      (60ULL * 1000ULL)       
#define DEEP_SLEEP_US       (120ULL * 1000000ULL)   
#define ECHO_TIMEOUT_US     30000ULL                

const float TANK_HEIGHT_CM = 100.0f;
RTC_DATA_ATTR uint32_t bootCount = 0;

void sensorPowerOn() {
#if USE_POWER_GATE
    pinMode(SENSOR_PWR_PIN, OUTPUT);
    digitalWrite(SENSOR_PWR_PIN, HIGH);
    delay(50); 
#endif
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);
}

void sensorPowerOff() {
#if USE_POWER_GATE
    pinMode(TRIG_PIN, INPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(SENSOR_PWR_PIN, LOW);
#endif
}

float measureDistanceCm() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    int64_t waitStart = esp_timer_get_time();
    while (digitalRead(ECHO_PIN) == LOW) {
        if ((esp_timer_get_time() - waitStart) > ECHO_TIMEOUT_US) {
            return -1.0f; 
        }
    }
    int64_t echoStart = esp_timer_get_time();
    while (digitalRead(ECHO_PIN) == HIGH) {
        if ((esp_timer_get_time() - echoStart) > ECHO_TIMEOUT_US) {
            return -1.0f; 
        }
    }
    int64_t echoDuration = esp_timer_get_time() - echoStart;
    return (echoDuration * 0.0343f) / 2.0f;
}

void setup() {
    setCpuFrequencyMhz(80);

    Serial.begin(115200);
    delay(100); 

    bootCount++;
    int64_t cycleStartUs = esp_timer_get_time();

    Serial.printf("Siklus bangun ke-%lu (Arduino-ESP32 Core %d.%d.%d)\n",
                  bootCount, ESP_ARDUINO_VERSION_MAJOR,
                  ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);

    sensorPowerOn();

    float sumDistance = 0.0f;
    int validSamples = 0;

    for (int i = 0; i < SAMPLE_COUNT; i++) {
        float d = measureDistanceCm();
        if (d > 0.0f) {
            sumDistance += d;
            validSamples++;
            Serial.printf("  Ping %d: %.2f cm\n", i + 1, d);
        } else {
            Serial.printf("  Ping %d: Timeout / gagal baca\n", i + 1);
        }

        if (i < SAMPLE_COUNT - 1) {
            Serial.flush(); 
            esp_sleep_enable_timer_wakeup(LIGHT_SLEEP_US);
            esp_light_sleep_start();
        }
    }

    sensorPowerOff();

    if (validSamples > 0) {
        float avgDistance = sumDistance / validSamples;
        float waterHeight = constrain(TANK_HEIGHT_CM - avgDistance, 0.0f, TANK_HEIGHT_CM);
        float waterPercent = (waterHeight / TANK_HEIGHT_CM) * 100.0f;

        Serial.printf("Jarak rata-rata : %.2f cm\n", avgDistance);
        Serial.printf("Ketinggian air  : %.2f cm (%.1f%%)\n", waterHeight, waterPercent);
    } else {
        Serial.println("Gagal mendapatkan pembacaan sensor yang valid.");
    }

    int64_t totalAwakeMs = (esp_timer_get_time() - cycleStartUs) / 1000LL;
    Serial.printf("Total durasi siklus (aktif + light-sleep): %lld ms\n", totalAwakeMs);
    Serial.println("Masuk Deep-Sleep selama 120 detik...");
    Serial.flush();

    esp_sleep_enable_timer_wakeup(DEEP_SLEEP_US);
    esp_deep_sleep_start();
}

void loop() {
}
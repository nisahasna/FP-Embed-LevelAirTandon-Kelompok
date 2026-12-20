#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_sleep.h"
#include "esp_timer.h"
#include "driver/rtc_io.h"
#include "web_ui.h"

#define TRIG_PIN        26
#define ECHO_PIN        25
#define BOOT_BTN_PIN    GPIO_NUM_0

#define TANK_HEIGHT     100.0f
#define SAMPLE_COUNT    5
#define LIGHT_SLEEP_US  (60ULL * 1000ULL)
#define AP_TIME_SEC     45
#define DEEP_SLEEP_SEC  120
#define ECHO_TIMEOUT_US 30000LL
#define MAX_DATA        30

const char *WIFI_SSID = "TandonAir-ESP32";
const char *WIFI_PASS = "12345678";

struct DataAir {
    uint32_t cycle;
    float dist;
    float water;
    float pct;
    uint8_t valid;
    uint32_t actMs;
    uint32_t lightMs;
};

RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR bool autoCycle = false;
RTC_DATA_ATTR DataAir riwayat[MAX_DATA];
RTC_DATA_ATTR uint8_t jumlahData = 0;
RTC_DATA_ATTR uint8_t posisiData = 0;
RTC_DATA_ATTR float pingTerakhir[SAMPLE_COUNT];

WebServer server(80);
esp_sleep_wakeup_cause_t penyebabBangun;
uint32_t apStartMs = 0;

float bacaJarak() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    int64_t mulai = esp_timer_get_time();
    while (digitalRead(ECHO_PIN) == LOW) {
        if (esp_timer_get_time() - mulai > ECHO_TIMEOUT_US) {
            return -1.0f;
        }
    }

    int64_t echoMulai = esp_timer_get_time();
    while (digitalRead(ECHO_PIN) == HIGH) {
        if (esp_timer_get_time() - echoMulai > ECHO_TIMEOUT_US) {
            return -1.0f;
        }
    }

    int64_t durasi = esp_timer_get_time() - echoMulai;
    return (durasi * 0.0343f) / 2.0f;
}

const char *teksBangun() {
    if (penyebabBangun == ESP_SLEEP_WAKEUP_TIMER) return "Timer 2 Menit";
    if (penyebabBangun == ESP_SLEEP_WAKEUP_EXT0) return "Tombol BOOT";
    return "Power-On";
}

DataAir dataTerakhir() {
    DataAir d = {};
    if (jumlahData == 0) return d;
    uint8_t idx = (posisiData + MAX_DATA - 1) % MAX_DATA;
    return riwayat[idx];
}

void ukurTandon(bool pakaiLightSleep) {
    int64_t awalSiklus = esp_timer_get_time();
    int64_t totalLight = 0;

    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);
    delay(50);

    float totalJarak = 0.0f;
    uint8_t valid = 0;

    for (int i = 0; i < SAMPLE_COUNT; i++) {
        float j = bacaJarak();
        pingTerakhir[i] = j;

        if (j > 0.0f) {
            totalJarak += j;
            valid++;
            Serial.printf("Ping %d: %.2f cm\n", i + 1, j);
        } else {
            Serial.printf("Ping %d: Timeout\n", i + 1);
        }

        if (i < SAMPLE_COUNT - 1) {
            if (pakaiLightSleep) {
                Serial.flush();
                int64_t tTidur = esp_timer_get_time();
                esp_sleep_enable_timer_wakeup(LIGHT_SLEEP_US);
                esp_light_sleep_start();
                totalLight += esp_timer_get_time() - tTidur;
            } else {
                delay(60);
                totalLight += LIGHT_SLEEP_US;
            }
        }
    }

    int64_t totalWaktu = esp_timer_get_time() - awalSiklus;
    int64_t waktuAktif = totalWaktu - totalLight;
    if (waktuAktif < 1000LL) waktuAktif = 1000LL;

    DataAir d = {};
    d.cycle = bootCount;
    d.valid = valid;
    d.actMs = (uint32_t)(waktuAktif / 1000LL);
    d.lightMs = (uint32_t)(totalLight / 1000LL);

    if (valid > 0) {
        d.dist = totalJarak / valid;
        d.water = constrain(TANK_HEIGHT - d.dist, 0.0f, TANK_HEIGHT);
        d.pct = (d.water / TANK_HEIGHT) * 100.0f;
        Serial.printf("Tinggi air: %.2f cm (%.1f%%)\n", d.water, d.pct);
    } else {
        d.dist = -1.0f;
        d.water = 0.0f;
        d.pct = 0.0f;
        Serial.println("Pembacaan gagal");
    }

    riwayat[posisiData] = d;
    posisiData = (posisiData + 1) % MAX_DATA;
    if (jumlahData < MAX_DATA) {
        jumlahData++;
    }
}

uint32_t sisaWaktuAp() {
    if (!autoCycle) return AP_TIME_SEC;
    uint32_t lewat = (millis() - apStartMs) / 1000UL;
    if (lewat >= AP_TIME_SEC) return 0;
    return AP_TIME_SEC - lewat;
}

String buatJson() {
    DataAir akhir = dataTerakhir();
    String s = "{";
    s += "\"autoCycle\":" + String(autoCycle ? "true" : "false") + ",";
    s += "\"bootCount\":" + String(bootCount) + ",";
    s += "\"wakeupReason\":\"" + String(teksBangun()) + "\",";
    s += "\"coreVersion\":\"" + String(ESP_ARDUINO_VERSION_MAJOR) + "." +
         String(ESP_ARDUINO_VERSION_MINOR) + "." +
         String(ESP_ARDUINO_VERSION_PATCH) + "\",";
    s += "\"tankHeightCm\":" + String(TANK_HEIGHT, 1) + ",";
    s += "\"sampleCount\":" + String(SAMPLE_COUNT) + ",";
    s += "\"validSamples\":" + String(akhir.valid) + ",";
    s += "\"distanceCm\":" + String(akhir.dist, 2) + ",";
    s += "\"waterHeightCm\":" + String(akhir.water, 2) + ",";
    s += "\"waterPercent\":" + String(akhir.pct, 2) + ",";
    s += "\"activeMs\":" + String(akhir.actMs) + ",";
    s += "\"lightSleepMs\":" + String(akhir.lightMs) + ",";
    s += "\"apTimeSec\":" + String(AP_TIME_SEC) + ",";
    s += "\"deepSleepSec\":" + String(DEEP_SLEEP_SEC) + ",";
    s += "\"apRemainingSec\":" + String(sisaWaktuAp()) + ",";

    s += "\"lastPings\":[";
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        if (i > 0) s += ",";
        s += String(pingTerakhir[i], 2);
    }
    s += "],\"history\":[";

    uint8_t awal = (jumlahData == MAX_DATA) ? posisiData : 0;
    for (uint8_t i = 0; i < jumlahData; i++) {
        uint8_t idx = (awal + i) % MAX_DATA;
        if (i > 0) s += ",";
        s += "{\"cycle\":" + String(riwayat[idx].cycle) +
             ",\"dist\":" + String(riwayat[idx].dist, 2) +
             ",\"water\":" + String(riwayat[idx].water, 2) +
             ",\"pct\":" + String(riwayat[idx].pct, 1) +
             ",\"valid\":" + String(riwayat[idx].valid) +
             ",\"act\":" + String(riwayat[idx].actMs) +
             ",\"lgt\":" + String(riwayat[idx].lightMs) + "}";
    }
    s += "]}";
    return s;
}

void masukDeepSleep() {
    Serial.println("Masuk Deep-Sleep 120 detik");
    Serial.flush();

    server.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);

    rtc_gpio_init(BOOT_BTN_PIN);
    rtc_gpio_set_direction(BOOT_BTN_PIN, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_en(BOOT_BTN_PIN);
    rtc_gpio_pulldown_dis(BOOT_BTN_PIN);
    esp_sleep_enable_ext0_wakeup(BOOT_BTN_PIN, 0);

    esp_sleep_enable_timer_wakeup((uint64_t)DEEP_SLEEP_SEC * 1000000ULL);
    esp_deep_sleep_start();
}

void handleHome() {
    server.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
}

void handleData() {
    server.send(200, "application/json", buatJson());
}

void handleStart() {
    bootCount++;
    ukurTandon(false);
    autoCycle = true;
    apStartMs = millis();
    server.send(200, "application/json", buatJson());
}

void handleStop() {
    autoCycle = false;
    server.send(200, "application/json", buatJson());
}

void nyalakanWifi() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_SSID, WIFI_PASS);

    server.on("/", HTTP_GET, handleHome);
    server.on("/api/data", HTTP_GET, handleData);
    server.on("/api/start", HTTP_POST, handleStart);
    server.on("/api/stop", HTTP_POST, handleStop);
    server.onNotFound(handleHome);
    server.begin();

    apStartMs = millis();
    Serial.println(WiFi.softAPIP());
}

void setup() {
    setCpuFrequencyMhz(80);
    rtc_gpio_deinit(BOOT_BTN_PIN);

    Serial.begin(115200);
    delay(20);

    penyebabBangun = esp_sleep_get_wakeup_cause();
    bootCount++;

    Serial.printf("Siklus %lu (%s)\n", (unsigned long)bootCount, teksBangun());

    ukurTandon(true);
    nyalakanWifi();
}

void loop() {
    server.handleClient();

    if (autoCycle && (millis() - apStartMs >= (uint32_t)AP_TIME_SEC * 1000UL)) {
        masukDeepSleep();
    }

    delay(10);
}

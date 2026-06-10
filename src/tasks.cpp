#include "tasks.h"
#include "state.h"
#include "config.h"
#include "logger.h"
#include "weather.h"
#include "protocol.h"
#include "mqtt_handler.h"
#include "net.h"
#include <esp32_smartdisplay.h>
#include <WiFi.h>
#include <time.h>
#include <esp_heap_caps.h>

// ── LVGL 태스크 ───────────────────────────────────────────
void lvglTask(void* param) {
    while (true) {
        if (xSemaphoreTake(lvglMutex, portMAX_DELAY)) {
            lv_timer_handler();
            xSemaphoreGive(lvglMutex);
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// ── 메인 태스크 ───────────────────────────────────────────
void mainTask(void* param) {
    initWiFi();
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setKeepAlive(60);
    mqttClient.setBufferSize(512);
    connectMQTT();
    static uint32_t lastClock = 0;
    static uint32_t lastHeapLog = 0;
    while (true) {
        if (millis() - lastClock > 1000) {
            lastClock = millis();
            struct tm t;
            if (getLocalTime(&t)) {
                char timeBuf[8], dateBuf[20];
                strftime(timeBuf, sizeof(timeBuf), "%H:%M", &t);
                strftime(dateBuf, sizeof(dateBuf), "%Y.%m.%d", &t);
                if (xSemaphoreTake(lvglMutex, MUTEX_TIMEOUT_MS)) {
                    if (clockLbl) lv_label_set_text(clockLbl, timeBuf);
                    if (dateLbl)  lv_label_set_text(dateLbl, dateBuf);
                    xSemaphoreGive(lvglMutex);
                }
            }
        }
        if (WiFi.status() == WL_CONNECTED &&
            (lastWeatherUpdate == 0 || millis() - lastWeatherUpdate > (weatherLoaded ? 600000 : 30000))) {
            lastWeatherUpdate = millis();
            fetchWeather();
        }
        { static uint32_t lastSync = 0;
          if (millis() - lastSync > 60000) { lastSync = millis(); broadcastSyncPacket(); } }
        if (millis() - lastHeapLog > 300000) {
            lastHeapLog = millis();
            Serial.printf("[MON] heap=%d largest=%d\n",
                heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
        }
        PktCmd cmd;
        while (xQueueReceive(pktQueue, &cmd, 0) == pdTRUE) {
            broadcastPacket(cmd.shape, cmd.state);
            publishStatus(cmd.shape, cmd.state);
        }
        if (!mqttClient.connected()) connectMQTT();
        else mqttClient.loop();
        handleClients();
        updateLogUI();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
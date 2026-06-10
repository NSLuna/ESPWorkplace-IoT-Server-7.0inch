#include "mqtt_handler.h"
#include "state.h"
#include "config.h"
#include "logger.h"
#include "protocol.h"
#include "ui.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

static uint32_t lastMqttReconnect = 0;
static uint8_t  mqttFailCount     = 0;

// ── MQTT 수신 ─────────────────────────────────────────────
void mqttCallback(char* topic, byte* payload, unsigned int length) {
    char msg[128] = "";
    for (unsigned int i = 0; i < length && i < sizeof(msg)-1; i++) msg[i] = (char)payload[i];
    addLog(msg);
    JsonDocument doc;
    if (deserializeJson(doc, msg) != DeserializationError::Ok) return;
    const char* shapeStr = doc["shape"];
    if (!shapeStr) return;
    uint8_t shape = 0;
    if      (strcmp(shapeStr, "circle")   == 0) shape = PKT_SHAPE_CIRCLE;
    else if (strcmp(shapeStr, "triangle") == 0) shape = PKT_SHAPE_TRIANGLE;
    else if (strcmp(shapeStr, "fan1")     == 0) shape = PKT_SHAPE_SQUARE;
    else if (strcmp(shapeStr, "fan2")     == 0) shape = PKT_SHAPE_FAN2;
    else return;
    uint8_t state = 0;
    if (shape == PKT_SHAPE_CIRCLE || shape == PKT_SHAPE_TRIANGLE) {
        const char* stateStr = doc["state"];
        if (!stateStr) return;
        state = (strcmp(stateStr, "on") == 0) ? PKT_STATE_ON : PKT_STATE_OFF;
    } else {
        state = (uint8_t)(int)doc["speed"];
        if (state > 3) state = 0;
    }
    if (xSemaphoreTake(lvglMutex, MUTEX_TIMEOUT_MS)) {
        switch (shape) {
            case PKT_SHAPE_CIRCLE:   circleOn   = (state == PKT_STATE_ON); updateCircleStyle();   break;
            case PKT_SHAPE_TRIANGLE: triangleOn = (state == PKT_STATE_ON); updateTriangleStyle(); break;
            case PKT_SHAPE_SQUARE:   fan1Speed  = state; updateFanUI(0, fan1Speed); break;
            case PKT_SHAPE_FAN2:     fan2Speed  = state; updateFanUI(1, fan2Speed); break;
        }
        xSemaphoreGive(lvglMutex);
    }
    broadcastPacket(shape, state);
    publishStatus(shape, state);
}

// ── MQTT 연결 ─────────────────────────────────────────────
void connectMQTT() {
    if (WiFi.status() != WL_CONNECTED) return;
    if (mqttClient.connected()) return;
    uint32_t backoff = 5000 * (1 << mqttFailCount);
    if (backoff > 60000) backoff = 60000;
    if (millis() - lastMqttReconnect < backoff) return;
    lastMqttReconnect = millis();
    char clientId[32];
    snprintf(clientId, sizeof(clientId), "esp32srv-%06X", (uint32_t)(ESP.getEfuseMac() & 0xFFFFFF));
    if (mqttClient.connect(clientId, NULL, NULL, MQTT_TOPIC_STATUS, 0, true, "{\"server\":\"offline\"}")) {
        mqttFailCount = 0;
        addLog("MQTT Connected!");
        mqttClient.subscribe(MQTT_TOPIC_CONTROL);
        mqttClient.publish(MQTT_TOPIC_STATUS, "{\"server\":\"online\"}", true);
        updateMqttUI(true);
    } else {
        if (mqttFailCount < 5) mqttFailCount++;
        updateMqttUI(false);
    }
}

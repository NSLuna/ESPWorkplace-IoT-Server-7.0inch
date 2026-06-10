#include "protocol.h"
#include "state.h"
#include "config.h"
#include "ui.h"
#include <ArduinoJson.h>
#include <time.h>

// ── 패킷 브로드캐스트 ─────────────────────────────────────
void broadcastPacket(uint8_t shape, uint8_t state) {
    uint8_t pkt[PKT_SIZE] = {0};
    pkt[PKT_IDX_HEADER] = PKT_HEADER;
    pkt[PKT_IDX_SHAPE]  = shape;
    pkt[PKT_IDX_STATE]  = state;
    pkt[PKT_IDX_SOURCE] = PKT_SRC_SERVER;
    pkt[PKT_IDX_CHKSUM] = shape ^ state ^ PKT_SRC_SERVER;
    pkt[PKT_IDX_TAIL]   = PKT_TAIL;
    for (int i = 0; i < 4; i++) {
        if (clients[i] && clients[i].connected()) clients[i].write(pkt, PKT_SIZE);
    }
}

// ── 싱크 패킷 ─────────────────────────────────────────────
void broadcastSyncPacket() {
    struct tm t;
    if (!getLocalTime(&t)) return;
    uint8_t pkt[SYNC_SIZE] = {0};
    pkt[0]  = SYNC_HEADER;
    pkt[1]  = (uint8_t)t.tm_hour;
    pkt[2]  = (uint8_t)t.tm_min;
    pkt[3]  = (uint8_t)(t.tm_year % 100);
    pkt[4]  = (uint8_t)(t.tm_mon + 1);
    pkt[5]  = (uint8_t)t.tm_mday;
    int tempInt = (int)lastSyncTemp;
    int tempDec = (int)((lastSyncTemp - tempInt) * 10);
    if (tempDec < 0) tempDec = -tempDec;
    pkt[6]  = (uint8_t)(tempInt & 0xFF);
    pkt[7]  = (uint8_t)(tempDec & 0xFF);
    pkt[8]  = (uint8_t)(lastSyncWcode & 0xFF);
    pkt[9]  = pkt[1]^pkt[2]^pkt[3]^pkt[4]^pkt[5]^pkt[6]^pkt[7]^pkt[8];
    pkt[10] = 0x00;
    pkt[11] = SYNC_TAIL;
    for (int i = 0; i < 4; i++) {
        if (clients[i] && clients[i].connected()) clients[i].write(pkt, SYNC_SIZE);
    }
}

// ── MQTT 상태 발행 ────────────────────────────────────────
void publishStatus(uint8_t shape, uint8_t state) {
    if (!mqttClient.connected()) return;
    JsonDocument doc;
    const char* shapeName =
        shape == PKT_SHAPE_CIRCLE   ? "circle"   :
        shape == PKT_SHAPE_TRIANGLE ? "triangle" :
        shape == PKT_SHAPE_SQUARE   ? "fan1"     :
        shape == PKT_SHAPE_FAN2     ? "fan2"     : "unknown";
    doc["shape"] = shapeName;
    if (shape == PKT_SHAPE_CIRCLE || shape == PKT_SHAPE_TRIANGLE)
        doc["state"] = (state == PKT_STATE_ON) ? "on" : "off";
    else
        doc["speed"] = (int)state;
    char payload[64];
    serializeJson(doc, payload);
    mqttClient.publish(MQTT_TOPIC_STATUS, payload);
}

// ── TCP 패킷 파싱 ─────────────────────────────────────────
void parsePacket(uint8_t* pkt) {
    if (pkt[PKT_IDX_HEADER] != PKT_HEADER) return;
    if (pkt[PKT_IDX_TAIL]   != PKT_TAIL)   return;
    if ((pkt[PKT_IDX_SHAPE] ^ pkt[PKT_IDX_STATE] ^ pkt[PKT_IDX_SOURCE]) != pkt[PKT_IDX_CHKSUM]) return;
    if (pkt[PKT_IDX_SOURCE] == PKT_SRC_SERVER) return;
    uint8_t shape = pkt[PKT_IDX_SHAPE];
    uint8_t state = pkt[PKT_IDX_STATE];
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

#pragma once
#include <Arduino.h>

// ── WiFi / TCP ─────────────────────────────────────────────
#define WIFI_SSID     "spaceshipA"
#define WIFI_PASSWORD "spaceshipA"
#define AP_SSID       "ESP32-Server"
#define AP_PASSWORD   "12345678"
#define TCP_PORT      8080

// ── MQTT (공개 브로커) ─────────────────────────────────────
#define MQTT_BROKER          "broker.hivemq.com"
#define MQTT_PORT            1883
#define MQTT_ID              "esp32-server"
#define MQTT_TOPIC_CONTROL   "esp32/control"
#define MQTT_TOPIC_STATUS    "esp32/status"

// ── 패킷 구조 ──────────────────────────────────────────────
#define PKT_HEADER          0xAA
#define PKT_TAIL            0xFF
#define PKT_SIZE            12
#define PKT_IDX_HEADER      0
#define PKT_IDX_SHAPE       1
#define PKT_IDX_STATE       2
#define PKT_IDX_SOURCE      3
#define PKT_IDX_CHKSUM      4
#define PKT_IDX_TAIL        11
#define PKT_SRC_SERVER      0x01
#define PKT_SRC_CLIENT      0x02
#define PKT_SHAPE_CIRCLE    0x01
#define PKT_SHAPE_TRIANGLE  0x02
#define PKT_SHAPE_SQUARE    0x03
#define PKT_SHAPE_FAN2      0x04
#define PKT_STATE_ON        0x01
#define PKT_STATE_OFF       0x00
#define MUTEX_TIMEOUT_MS    pdMS_TO_TICKS(100)

// ── 싱크 패킷 ──────────────────────────────────────────────
#define SYNC_HEADER         0xBB
#define SYNC_TAIL           0xFF
#define SYNC_SIZE           12

// ── 날씨 ───────────────────────────────────────────────────
#define WEATHER_LAT  "37.24"
#define WEATHER_LON  "127.18"

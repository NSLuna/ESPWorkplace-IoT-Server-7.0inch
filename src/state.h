#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <lvgl.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include "config.h"

// ── 버튼→패킷 큐 항목 ──────────────────────────────────────
struct PktCmd { uint8_t shape; uint8_t state; };

// ── 동기화 객체 (setup()에서 생성) ────────────────────────
extern SemaphoreHandle_t lvglMutex;
extern SemaphoreHandle_t logMutex;
extern QueueHandle_t     pktQueue;

// ── TCP ────────────────────────────────────────────────────
extern WiFiServer tcpServer;
extern WiFiClient clients[4];
extern uint8_t    clientCount;

// ── MQTT ───────────────────────────────────────────────────
extern WiFiClient   mqttWifi;
extern PubSubClient mqttClient;

// ── 도형/팬 상태 ───────────────────────────────────────────
extern bool    circleOn;
extern bool    triangleOn;
extern uint8_t fan1Speed;
extern uint8_t fan2Speed;

// ── 날씨 싱크 값 ───────────────────────────────────────────
extern float    lastSyncTemp;
extern int      lastSyncWcode;
extern bool     weatherLoaded;
extern uint32_t lastWeatherUpdate;

// ── LVGL 객체 (공유 핸들) ──────────────────────────────────
extern lv_obj_t* scrMain;
extern lv_obj_t* scrSettings;
extern lv_obj_t* circleBtn;
extern lv_obj_t* triangleBtn;
extern lv_obj_t* fan1Arc;
extern lv_obj_t* fan1Slider;
extern lv_obj_t* fan1SpeedLbl;
extern lv_obj_t* fan2Arc;
extern lv_obj_t* fan2Slider;
extern lv_obj_t* fan2SpeedLbl;
extern lv_obj_t* clockLbl;
extern lv_obj_t* dateLbl;
extern lv_obj_t* weatherLbl;
extern lv_obj_t* weatherDesc;
extern lv_obj_t* weatherCard;
extern lv_obj_t* btnAllOff;
extern lv_obj_t* btnAllOn;
extern lv_obj_t* logLabel;
extern lv_obj_t* wifiDot;
extern lv_obj_t* staLabel;
extern lv_obj_t* apLabel;
extern lv_obj_t* mqttDot;
extern lv_obj_t* mqttLabel;
extern lv_obj_t* tabLogPanel;
extern lv_obj_t* tabMqttPanel;
extern lv_obj_t* tabBtnLog;
extern lv_obj_t* tabBtnMqtt;
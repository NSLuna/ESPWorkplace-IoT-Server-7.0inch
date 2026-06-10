#pragma once
#include <Arduino.h>

// ── 위젯 상태 갱신 ─────────────────────────────────────────
void updateCircleStyle();
void updateTriangleStyle();
void updateFanUI(uint8_t fanIdx, uint8_t speed);
void updateAllBtnUI();
void updateWifiUI();
void updateMqttUI(bool connected);

// ── 화면 구성 ──────────────────────────────────────────────
void buildUI();

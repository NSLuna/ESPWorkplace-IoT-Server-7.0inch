#pragma once
#include <Arduino.h>
void connectMQTT();
void mqttCallback(char* topic, byte* payload, unsigned int length);

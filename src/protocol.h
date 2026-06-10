#pragma once
#include <Arduino.h>
void broadcastPacket(uint8_t shape, uint8_t state);
void broadcastSyncPacket();
void publishStatus(uint8_t shape, uint8_t state);
void parsePacket(uint8_t* pkt);

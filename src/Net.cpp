#include "net.h"
#include "state.h"
#include "config.h"
#include "logger.h"
#include "ui.h"
#include "protocol.h"
#include <WiFi.h>
#include "esp_wifi.h"
#include "lwip/dns.h"
#include <time.h>

static uint32_t lastWifiCheck = 0;

// ── WiFi 초기화 ───────────────────────────────────────────
void initWiFi() {
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    addLog("AP started!");
    WiFi.setAutoReconnect(true);
    WiFi.setSleep(false);
    Serial.printf("internal free: %d\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    addLog("WiFi connecting...");
    int retry = 0;
    while (WiFi.status() != WL_CONNECTED && retry < 20) { delay(500); retry++; }
    if (WiFi.status() == WL_CONNECTED) {
        IPAddress staticIP(192, 168, 0, 116);
        IPAddress gateway(192, 168, 0, 1);
        IPAddress subnet(255, 255, 255, 0);
        WiFi.config(staticIP, gateway, subnet,
                    IPAddress(8,8,8,8), IPAddress(8,8,4,4));
        char log[48];
        snprintf(log, sizeof(log), "STA: %s", WiFi.localIP().toString().c_str());
        addLog(log);
    } else addLog("WiFi FAILED!");
    tcpServer.begin();
    addLog("TCP Server ready!");
    configTime(9 * 3600, 0, "pool.ntp.org", "time.nist.gov");
    addLog("NTP syncing...");
    updateWifiUI();
}

// ── TCP 관리 ──────────────────────────────────────────────
void handleClients() {
    if (millis() - lastWifiCheck > 50) {
        lastWifiCheck = millis();
        if (WiFi.status() == WL_CONNECTED) {
            ip_addr_t dns0 = *dns_getserver(0);
            if (ip_addr_isany(&dns0)) {
                WiFi.config(WiFi.localIP(), WiFi.gatewayIP(), WiFi.subnetMask(),
                            IPAddress(8,8,8,8), IPAddress(8,8,4,4));
                addLog("DNS re-applied");
            }
        } else updateWifiUI();
    }
    for (int i = 0; i < 4; i++) {
        if (clients[i] && !clients[i].connected()) {
            clients[i].stop(); clients[i] = WiFiClient();
            if (clientCount > 0) clientCount--;
            updateWifiUI();
        }
    }
    WiFiClient newClient = tcpServer.accept();
    if (newClient) {
        for (int i = 0; i < 4; i++) {
            if (!clients[i]) {
                clients[i] = newClient; clientCount++;
                char log[32];
                snprintf(log, sizeof(log), "Client %d connected!", i+1);
                addLog(log); updateWifiUI();
                broadcastPacket(PKT_SHAPE_CIRCLE, circleOn ? PKT_STATE_ON : PKT_STATE_OFF);
                broadcastPacket(PKT_SHAPE_TRIANGLE, triangleOn ? PKT_STATE_ON : PKT_STATE_OFF);
                broadcastPacket(PKT_SHAPE_SQUARE, fan1Speed);
                broadcastPacket(PKT_SHAPE_FAN2, fan2Speed);
                break;
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        if (!clients[i] || !clients[i].connected()) continue;
        while (clients[i].available() > 0) {
            if (clients[i].peek() != PKT_HEADER) { clients[i].read(); continue; }
            if (clients[i].available() < PKT_SIZE) break;
            uint8_t pkt[PKT_SIZE];
            clients[i].read(pkt, PKT_SIZE);
            parsePacket(pkt);
        }
    }
}
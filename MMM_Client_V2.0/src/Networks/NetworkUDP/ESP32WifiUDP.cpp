#include "ESP32WifiUDP.h"

#if defined(CFG_MMM_NETWORK_UDP) && defined(ARDUINO_ARCH_ESP32)

#include <WiFi.h>

void ESP32WifiUDPBase::beginStation(bool persistent) {
    WiFi.persistent(persistent);
    WiFi.mode(WIFI_STA);
#ifndef CFG_MMM_NETWORK_UDP_WIFI_ALLOW_SLEEP
    // Keep unicast MIDI from waiting for an access point's power-save delivery window. (This sucked to find)
    if (WiFi.getSleep() != WIFI_PS_NONE && !WiFi.setSleep(false)) {
        log_e("Could not disable Wi-Fi power saving for UDP MIDI");
    }
#endif
    WiFi.setAutoReconnect(true);
}

IPAddress ESP32WifiUDPBase::pollInterface() {
    return WiFi.status() == WL_CONNECTED ? WiFi.localIP() : IPAddress(0, 0, 0, 0);
}

#ifndef CFG_MMM_NETWORK_UDP_WIFI_PORTAL

#if !defined(CFG_MMM_NETWORK_UDP_WIFI_SSID) || !defined(CFG_MMM_NETWORK_UDP_WIFI_PASSWORD)
    #error "Set CFG_MMM_NETWORK_UDP_WIFI_SSID and CFG_MMM_NETWORK_UDP_WIFI_PASSWORD"
#endif

void ESP32WifiUDP::beginInterface() {
    beginStation(false);
    WiFi.begin(CFG_MMM_NETWORK_UDP_WIFI_SSID, CFG_MMM_NETWORK_UDP_WIFI_PASSWORD);
}

#endif
#endif

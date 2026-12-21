#include "ESP32WifiPortalUDP.h"

#if defined(CFG_MMM_NETWORK_UDP) && defined(ARDUINO_ARCH_ESP32) && defined(CFG_MMM_NETWORK_UDP_WIFI_PORTAL)

#include <WiFi.h>

#if defined(CFG_MMM_NETWORK_UDP_WIFI_SSID) || defined(CFG_MMM_NETWORK_UDP_WIFI_PASSWORD)
    #error "Select either ESP32 UDP build-time Wi-Fi credentials or the setup portal"
#endif
#ifndef CFG_MMM_NETWORK_UDP_PORTAL_PASSWORD
    #error "Set a private CFG_MMM_NETWORK_UDP_PORTAL_PASSWORD (8 to 63 characters)"
#endif

namespace {
constexpr char portalPassword[] = CFG_MMM_NETWORK_UDP_PORTAL_PASSWORD;
static_assert(sizeof(portalPassword) >= 9 && sizeof(portalPassword) <= 64,
              "The UDP Wi-Fi setup AP password must have 8 to 63 characters");
constexpr unsigned long portalDelayMs = 15000;
constexpr char portalPage[] =
    "<!doctype html><meta name='viewport' content='width=device-width'>"
    "<title>MMM Wi-Fi setup</title><h1>MMM Wi-Fi setup</h1>"
    "<form action='/wifi' method='post'><label>Network (SSID) "
    "<input name='ssid' required maxlength='32'></label><br>"
    "<label>Password <input name='password' type='password' maxlength='63'></label><br>"
    "<button>Connect</button></form>";
}

void ESP32WifiPortalUDP::beginInterface() {
    beginStation(true);
    m_offlineSince = millis();
    WiFi.begin();
    m_portal.onNotFound([this]() { m_portal.send(200, "text/html", portalPage); });
    m_portal.on("/wifi", HTTP_POST, [this]() {
        const String ssid = m_portal.arg("ssid");
        const String password = m_portal.arg("password");
        if (ssid.length() == 0 || ssid.length() > 32 || password.length() > 63 ||
            (password.length() != 0 && password.length() < 8)) {
            m_portal.send(400, "text/plain", "Enter an SSID and a password of 8 to 63 characters (blank for an open network).");
            return;
        }
        m_portal.send(202, "text/plain", "Connecting. If the setup network stays online, reopen 192.168.4.1 to retry.");
        WiFi.begin(ssid.c_str(), password.c_str());
    });
}

IPAddress ESP32WifiPortalUDP::pollInterface() {
    const IPAddress address = ESP32WifiUDPBase::pollInterface();
    servicePortal(address != IPAddress(0, 0, 0, 0));
    return address;
}

void ESP32WifiPortalUDP::servicePortal(bool connected) {
    if (connected) {
        m_offlineSince = millis();
        if (m_portalActive) {
            m_portal.stop();
            m_dns.stop();
            WiFi.softAPdisconnect(true);
            m_portalActive = false;
        }
    } else if (m_portalActive) {
        m_dns.processNextRequest();
        m_portal.handleClient();
    } else if (millis() - m_offlineSince >= portalDelayMs) {
        m_offlineSince = millis();
        char name[24];
        snprintf(name, sizeof(name), "MMM-Setup-%06lX", static_cast<unsigned long>(ESP.getEfuseMac() >> 24) & 0xFFFFFFUL);
        if (WiFi.softAP(name, portalPassword)) {
            m_dns.start(53, "*", WiFi.softAPIP());
            m_portal.begin();
            m_portalActive = true;
        } else {
            log_e("Could not start UDP Wi-Fi setup AP");
        }
    }
}

#endif

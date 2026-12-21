#pragma once

#if defined(CFG_MMM_NETWORK_UDP) && defined(ARDUINO_ARCH_ESP32) && defined(CFG_MMM_NETWORK_UDP_WIFI_PORTAL)

#include "ESP32WifiUDP.h"
#include <DNSServer.h>
#include <WebServer.h>

class ESP32WifiPortalUDP final : public ESP32WifiUDPBase {
private:
    void beginInterface() override;
    IPAddress pollInterface() override;
    void servicePortal(bool connected);

    DNSServer m_dns;
    WebServer m_portal{IPAddress(192, 168, 4, 1), 80};
    unsigned long m_offlineSince = 0;
    bool m_portalActive = false;
};

#endif

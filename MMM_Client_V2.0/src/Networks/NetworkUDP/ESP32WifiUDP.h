#pragma once

#if defined(CFG_MMM_NETWORK_UDP) && defined(ARDUINO_ARCH_ESP32)

#include "NetworkUDPBase.h"
#include <WiFiUdp.h>

class ESP32WifiUDPBase : public NetworkUDPBase {
protected:
    void beginStation(bool persistent);
    IPAddress pollInterface() override;

private:
    UDP& socket() final { return m_udp; }
    WiFiUDP m_udp;
};

#ifndef CFG_MMM_NETWORK_UDP_WIFI_PORTAL
class ESP32WifiUDP final : public ESP32WifiUDPBase {
private:
    void beginInterface() override;
};
#endif

#endif
